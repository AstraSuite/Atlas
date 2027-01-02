#include "filesystemmodel.hpp"

#include "filesystementry.hpp"
#include "services/promptservice.hpp"
#include "util/format.hpp"
#include "util/paths.hpp"
#include "util/recent.hpp"

#include <KCoreDirLister>
#include <KIO/Job>
#include <KIO/ListJob>
#include <QRegularExpression>
#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QFileSystemWatcher>
#include <QFutureWatcher>
#include <QTimer>
#include <QUrlQuery>
#include <QtConcurrent>
#include <algorithm>

namespace atlas {

namespace {

QUrl normalize(const QUrl& url) {
    return url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}

// More than this many rows appearing or vanishing at once resets the view
// instead of animating each one.
constexpr qsizetype kGranularLimit = 300;

int naturalCompare(const QString& a, const QString& b) {
    thread_local QCollator collator = [] {
        QCollator c;
        c.setNumericMode(true);
        c.setCaseSensitivity(Qt::CaseInsensitive);
        return c;
    }();
    return collator.compare(a, b);
}

// Listing a server for the first time may ask to trust its host key, or
// warn about a certificate: give each list job Atlas's prompts.
class PromptingLister : public KCoreDirLister {
public:
    using KCoreDirLister::KCoreDirLister;

protected:
    void jobStarted(KIO::ListJob* job) override {
        attachPrompts(job);
        KCoreDirLister::jobStarted(job);
    }
};

} // namespace

FileSystemModel::FileSystemModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_lister(new PromptingLister(this)) {
    // Hidden files are filtered here, so toggling them needs no relisting.
    m_lister->setShowHiddenFiles(true);
    m_lister->setDelayedMimeTypes(true);
    m_lister->setAutoErrorHandlingEnabled(false);
    connect(m_lister, &KCoreDirLister::itemsAdded, this, &FileSystemModel::onItemsAdded);
    connect(m_lister, &KCoreDirLister::itemsDeleted, this, &FileSystemModel::onItemsDeleted);
    connect(m_lister, &KCoreDirLister::refreshItems, this, &FileSystemModel::onRefreshItems);
    connect(m_lister, &KCoreDirLister::clear, this, &FileSystemModel::clearEntries);
    connect(m_lister, &KCoreDirLister::clearDir, this, &FileSystemModel::onClearDir);
    connect(m_lister, &KCoreDirLister::completed, this, [this] { setLoading(false); });
    connect(m_lister, &KCoreDirLister::canceled, this, [this] { setLoading(false); });
    connect(m_lister, &KCoreDirLister::jobError, this, [this](KIO::Job* job) {
        setError(job->errorString());
        setLoading(false);
    });
    connect(m_lister, &KCoreDirLister::redirection, this, [this](const QUrl& oldUrl, const QUrl& newUrl) {
        if (normalize(oldUrl) != normalize(m_listUrl))
            return;
        const QList<FileSystemEntry*> entries = m_dirs.take(normalize(oldUrl));
        m_listUrl = newUrl;
        m_dirs.insert(normalize(newUrl), entries);
    });
}

FileSystemModel::~FileSystemModel() {
    if (m_sizeCancel)
        m_sizeCancel->store(true);
}

// ---- Properties ----

void FileSystemModel::setPath(const QString& path) {
    const QString expanded = paths::expandPath(path);
    if (m_path == expanded)
        return;
    m_path = expanded;
    Q_EMIT pathChanged();
    openListing();
}

void FileSystemModel::setFilterText(const QString& text) {
    if (m_filterText == text)
        return;
    m_filterText = text;
    Q_EMIT filterTextChanged();
    rebuild();
}

void FileSystemModel::setSearchQuery(const QString& query) {
    if (m_searchQuery == query)
        return;
    const bool wasListing = isSearchListing();
    m_searchQuery = query;
    Q_EMIT searchQueryChanged();
    const bool searching = !query.trimmed().isEmpty();
    if (m_isSearching != searching) {
        m_isSearching = searching;
        Q_EMIT isSearchingChanged();
    }
    // A folder search only filters what is already listed.
    if (wasListing || isSearchListing())
        openListing();
    else
        rebuild();
}

void FileSystemModel::setSearchSubfolders(bool on) {
    if (m_searchSubfolders == on)
        return;
    m_searchSubfolders = on;
    Q_EMIT searchSubfoldersChanged();
    if (m_isSearching)
        openListing();
}

void FileSystemModel::setNameFilters(const QStringList& filters) {
    if (m_nameFilters == filters)
        return;
    m_nameFilters = filters;
    Q_EMIT nameFiltersChanged();
    rebuild();
}

void FileSystemModel::setShowHidden(bool show) {
    if (m_showHidden == show)
        return;
    m_showHidden = show;
    Q_EMIT showHiddenChanged();
    rebuild();
}

void FileSystemModel::setShowDirsFirst(bool dirsFirst) {
    if (m_showDirsFirst == dirsFirst)
        return;
    m_showDirsFirst = dirsFirst;
    Q_EMIT showDirsFirstChanged();
    rebuild();
}

void FileSystemModel::setCaseSensitiveSort(bool sensitive) {
    if (m_caseSensitiveSort == sensitive)
        return;
    m_caseSensitiveSort = sensitive;
    Q_EMIT caseSensitiveSortChanged();
    rebuild();
}

void FileSystemModel::setSortField(int field) {
    if (m_sortField == field)
        return;
    m_sortField = field;
    Q_EMIT sortFieldChanged();
    rebuild();
}

void FileSystemModel::setSortOrder(int order) {
    if (m_sortOrder == order)
        return;
    m_sortOrder = order;
    Q_EMIT sortOrderChanged();
    rebuild();
}

void FileSystemModel::setLoading(bool loading) {
    if (m_isLoading == loading)
        return;
    m_isLoading = loading;
    Q_EMIT isLoadingChanged();
}

void FileSystemModel::setError(const QString& error) {
    if (m_errorString == error)
        return;
    m_errorString = error;
    Q_EMIT errorStringChanged();
}

// ---- Invokables ----

FileSystemEntry* FileSystemModel::get(int index) const {
    return index >= 0 && index < m_rows.size() ? m_rows.at(index) : nullptr;
}

int FileSystemModel::indexOfPath(const QString& path) const {
    for (qsizetype i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i)->path() == path)
            return static_cast<int>(i);
    }
    return -1;
}

int FileSystemModel::findFirstIndexByPrefix(const QString& prefix, int startIndex) const {
    const qsizetype size = m_rows.size();
    if (prefix.isEmpty() || size == 0)
        return -1;
    const qsizetype start = startIndex >= 0 && startIndex < size ? startIndex : 0;
    for (qsizetype n = 0; n < size; ++n) {
        const qsizetype i = (start + n) % size;
        if (m_rows.at(i)->name().startsWith(prefix, Qt::CaseInsensitive))
            return static_cast<int>(i);
    }
    return -1;
}

void FileSystemModel::refresh() {
    if (m_listUrl.isEmpty())
        return;
    if (isRecentMode()) {
        loadRecent();
        return;
    }
    // A rescan reports only what changed, so the view doesn't flash.
    m_lister->updateDirectory(m_listUrl);
    for (const QString& path : std::as_const(m_expanded))
        m_lister->updateDirectory(paths::toUrl(path));
    startDirectorySize();
}

void FileSystemModel::toggleExpanded(const QString& path) {
    if (path.isEmpty())
        return;
    if (m_expanded.contains(path)) {
        const QString prefix = path + QLatin1Char('/');
        for (auto it = m_expanded.begin(); it != m_expanded.end();) {
            if (*it == path || it->startsWith(prefix)) {
                const QUrl url = paths::toUrl(*it);
                removeDir(url);
                m_lister->forgetDirs(url);
                it = m_expanded.erase(it);
            } else {
                ++it;
            }
        }
        rebuild();
        return;
    }
    m_expanded.insert(path);
    rebuild();
    m_lister->openUrl(paths::toUrl(path), KCoreDirLister::Keep);
}

void FileSystemModel::collapseAll() {
    if (m_expanded.isEmpty())
        return;
    for (const QString& path : std::as_const(m_expanded)) {
        const QUrl url = paths::toUrl(path);
        removeDir(url);
        m_lister->forgetDirs(url);
    }
    m_expanded.clear();
    rebuild();
}

bool FileSystemModel::isExpanded(const QString& path) const {
    return m_expanded.contains(path);
}

// ---- Listing ----

void FileSystemModel::openListing() {
    m_expanded.clear();
    clearEntries();
    setError({});
    if (m_path.isEmpty()) {
        m_listUrl.clear();
        m_lister->stop();
        setLoading(false);
        startDirectorySize();
        return;
    }
    if (isRecentMode()) {
        m_lister->stop();
        m_listUrl = QUrl(QStringLiteral("recent:///"));
        if (!m_recentWatcher) {
            m_recentWatcher = new QFileSystemWatcher(this);
            connect(m_recentWatcher, &QFileSystemWatcher::fileChanged, this, [this] {
                // Editors replace the file, which drops it from the watch.
                if (!m_recentWatcher->files().contains(recent::storePath()))
                    m_recentWatcher->addPath(recent::storePath());
                if (isRecentMode())
                    loadRecent();
            });
        }
        if (!m_recentWatcher->files().contains(recent::storePath()))
            m_recentWatcher->addPath(recent::storePath());
        setLoading(true);
        loadRecent();
        startDirectorySize();
        return;
    }
    if (isSearchListing()) {
        QUrl url(QStringLiteral("filenamesearch:/"));
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("search"), m_searchQuery.trimmed());
        query.addQueryItem(QStringLiteral("url"), paths::toUrl(m_path).toString());
        url.setQuery(query);
        m_listUrl = url;
    } else {
        m_listUrl = paths::toUrl(m_path);
    }
    setLoading(true);
    m_lister->openUrl(m_listUrl);
    startDirectorySize();
}

bool FileSystemModel::isRecentMode() const {
    return !isSearchListing() && paths::isRecent(m_path);
}

void FileSystemModel::loadRecent() {
    const quint64 generation = ++m_recentGeneration;
    auto* watcher = new QFutureWatcher<KFileItemList>(this);
    connect(watcher, &QFutureWatcher<KFileItemList>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        if (generation != m_recentGeneration || !isRecentMode())
            return;
        applyRecent(watcher->result());
        setLoading(false);
    });
    watcher->setFuture(QtConcurrent::run([] {
        KFileItemList items;
        for (const QString& path : recent::paths())
            items.append(KFileItem(QUrl::fromLocalFile(path)));
        return items;
    }));
}

// Recent files aren't sorted, so the folder list keeps the file's order.
void FileSystemModel::applyRecent(const KFileItemList& items) {
    const QUrl dir = normalize(m_listUrl);
    const QList<FileSystemEntry*> old = m_dirs.value(dir);
    QSet<FileSystemEntry*> kept;
    QList<FileSystemEntry*> ordered;
    QList<FileSystemEntry*> added;
    for (const KFileItem& item : items) {
        const QUrl key = normalize(item.url());
        FileSystemEntry* entry = m_byUrl.value(key);
        if (entry) {
            if (entry->item().time(KFileItem::ModificationTime) != item.time(KFileItem::ModificationTime) || entry->item().size() != item.size())
                entry->setItem(item);
        } else {
            entry = new FileSystemEntry(item, dir, this);
            m_byUrl.insert(key, entry);
            added.append(entry);
        }
        kept.insert(entry);
        ordered.append(entry);
    }
    QList<FileSystemEntry*> gone;
    for (FileSystemEntry* e : old) {
        if (!kept.contains(e)) {
            m_byUrl.remove(normalize(e->url()));
            gone.append(e);
        }
    }
    m_dirs.insert(dir, ordered);
    countFolders(added);
    rebuild();
    for (FileSystemEntry* e : gone)
        e->deleteLater();
}

void FileSystemModel::clearEntries() {
    beginResetModel();
    const int oldCount = count();
    m_rows.clear();
    for (const QList<FileSystemEntry*>& entries : std::as_const(m_dirs)) {
        for (FileSystemEntry* e : entries)
            e->deleteLater();
    }
    m_dirs.clear();
    m_byUrl.clear();
    endResetModel();
    if (oldCount != 0)
        Q_EMIT countChanged();
}

void FileSystemModel::onItemsAdded(const QUrl& dirUrl, const KFileItemList& items) {
    const QUrl dir = normalize(dirUrl);
    QList<FileSystemEntry*>& entries = m_dirs[dir];
    QList<FileSystemEntry*> added;
    added.reserve(items.size());
    for (const KFileItem& item : items) {
        const QUrl key = normalize(item.url());
        if (FileSystemEntry* existing = m_byUrl.value(key)) {
            existing->setItem(item);
            continue;
        }
        auto* entry = new FileSystemEntry(item, dir, this);
        entries.append(entry);
        m_byUrl.insert(key, entry);
        added.append(entry);
    }
    countFolders(added);
    scheduleRebuild();
}

void FileSystemModel::onItemsDeleted(const KFileItemList& items) {
    QList<FileSystemEntry*> gone;
    for (const KFileItem& item : items) {
        FileSystemEntry* entry = m_byUrl.take(normalize(item.url()));
        if (!entry)
            continue;
        m_dirs[entry->dirUrl()].removeOne(entry);
        if (entry->isDir()) {
            removeDir(normalize(item.url()));
            m_expanded.remove(entry->path());
        }
        gone.append(entry);
    }
    if (gone.isEmpty())
        return;
    // Drop the rows before the entries go.
    rebuild();
    for (FileSystemEntry* e : gone)
        e->deleteLater();
}

void FileSystemModel::onRefreshItems(const QList<QPair<KFileItem, KFileItem>>& items) {
    QList<FileSystemEntry*> changed;
    for (const auto& [oldItem, newItem] : items) {
        const QUrl oldKey = normalize(oldItem.url());
        FileSystemEntry* entry = m_byUrl.take(oldKey);
        if (!entry)
            continue;
        entry->setItem(newItem);
        m_byUrl.insert(normalize(newItem.url()), entry);
        changed.append(entry);
    }
    countFolders(changed);
    for (FileSystemEntry* entry : std::as_const(changed)) {
        const int row = static_cast<int>(m_rows.indexOf(entry));
        if (row >= 0) {
            const QModelIndex idx = index(row);
            Q_EMIT dataChanged(idx, idx);
        }
        Q_EMIT fileModified(entry->path());
    }
    scheduleRebuild();
}

void FileSystemModel::onClearDir(const QUrl& dirUrl) {
    if (normalize(dirUrl) == normalize(m_listUrl)) {
        clearEntries();
        return;
    }
    removeDir(dirUrl);
    rebuild();
}

// Forgets an expanded folder's entries (and those of folders below it).
void FileSystemModel::removeDir(const QUrl& dirUrl) {
    const QUrl dir = normalize(dirUrl);
    const QList<FileSystemEntry*> entries = m_dirs.take(dir);
    if (entries.isEmpty())
        return;
    for (FileSystemEntry* e : entries) {
        m_byUrl.remove(normalize(e->url()));
        if (e->isDir())
            removeDir(e->url());
    }
    // The rows still point at these until the next rebuild, which the
    // callers run before control returns to the event loop.
    for (FileSystemEntry* e : entries)
        e->deleteLater();
}

void FileSystemModel::scheduleRebuild() {
    if (m_rebuildPending)
        return;
    m_rebuildPending = true;
    QTimer::singleShot(0, this, [this] {
        if (m_rebuildPending)
            rebuild();
    });
}

// ---- Filtering, sorting and the folder tree ----

QList<FileSystemEntry*> FileSystemModel::filterAndSort(const QList<FileSystemEntry*>& source) const {
    const QString filter = m_filterText;
    const QString search = m_searchQuery.trimmed();
    const bool searchInFolder = m_isSearching && !m_searchSubfolders;
    const bool filtersActive = !m_nameFilters.isEmpty() && !m_nameFilters.contains(QStringLiteral("*"));
    // A bare suffix ("png") matches as "*.png"; anything else is a glob on
    // the whole name ("*.tar.gz", "Makefile"), as file choosers send them.
    QList<QRegularExpression> globs;
    if (filtersActive) {
        for (const QString& f : m_nameFilters) {
            const bool bareSuffix = !f.contains(QLatin1Char('*')) && !f.contains(QLatin1Char('?')) && !f.contains(QLatin1Char('['))
                && !f.contains(QLatin1Char('.'));
            const QString glob = bareSuffix ? QStringLiteral("*.") + f : f;
            globs.append(QRegularExpression(QRegularExpression::wildcardToRegularExpression(glob, QRegularExpression::UnanchoredWildcardConversion),
                QRegularExpression::CaseInsensitiveOption));
        }
    }
    QList<FileSystemEntry*> result;
    result.reserve(source.size());
    for (FileSystemEntry* e : source) {
        if (!m_showHidden && e->isHidden())
            continue;
        if (!filter.isEmpty() && !e->name().contains(filter, Qt::CaseInsensitive))
            continue;
        if (searchInFolder && !e->name().contains(search, Qt::CaseInsensitive))
            continue;
        if (filtersActive && !e->isDir()) {
            const QString name = e->name();
            const bool match = std::any_of(globs.cbegin(), globs.cend(), [&](const QRegularExpression& re) {
                const QRegularExpressionMatch m = re.match(name);
                return m.hasMatch() && m.capturedStart() == 0 && m.capturedLength() == name.size();
            });
            if (!match)
                continue;
        }
        result.append(e);
    }
    // Recent files keep the most-recent-first order they come in.
    if (paths::isRecent(m_path) && !isSearchListing())
        return result;

    const bool caseSensitive = m_caseSensitiveSort;
    const auto text = [caseSensitive](const QString& a, const QString& b) {
        return caseSensitive ? a.compare(b) : naturalCompare(a, b);
    };
    const auto cmp3 = [](auto a, auto b) { return a < b ? -1 : (a > b ? 1 : 0); };
    const bool ascending = m_sortOrder == 0;
    const int field = m_sortField;
    const bool dirsFirst = m_showDirsFirst;
    std::stable_sort(result.begin(), result.end(), [&](FileSystemEntry* a, FileSystemEntry* b) {
        if (dirsFirst && a->isDir() != b->isDir())
            return a->isDir();
        int res = 0;
        switch (field) {
        case SortBySize:
            res = cmp3(a->size(), b->size());
            break;
        case SortByDate:
            res = cmp3(a->lastModified(), b->lastModified());
            break;
        case SortByType:
            res = text(a->mimeDescription(), b->mimeDescription());
            break;
        case SortByDeleted:
            res = cmp3(a->deletionDate(), b->deletionDate());
            break;
        default:
            break;
        }
        if (res == 0)
            res = text(a->name(), b->name());
        return ascending ? res < 0 : res > 0;
    });
    return result;
}

void FileSystemModel::appendWithChildren(FileSystemEntry* entry, int depth, QList<FileSystemEntry*>& out) const {
    const bool open = entry->isDir() && m_expanded.contains(entry->path());
    entry->setTreeState(depth, open);
    out.append(entry);
    if (!open)
        return;
    for (FileSystemEntry* child : filterAndSort(m_dirs.value(normalize(entry->url()))))
        appendWithChildren(child, depth + 1, out);
}

void FileSystemModel::rebuild() {
    m_rebuildPending = false;
    const QList<FileSystemEntry*> top = filterAndSort(m_dirs.value(normalize(m_listUrl)));
    QList<FileSystemEntry*> target;
    target.reserve(top.size());
    for (FileSystemEntry* e : top)
        appendWithChildren(e, 0, target);
    syncRows(target);
}

// Turns the current rows into target with as few row signals as possible,
// so views can animate what came, went and moved.
void FileSystemModel::syncRows(const QList<FileSystemEntry*>& target) {
    const int oldCount = count();
    const QSet<FileSystemEntry*> targetSet(target.cbegin(), target.cend());
    const QSet<FileSystemEntry*> currentSet(m_rows.cbegin(), m_rows.cend());
    qsizetype changes = 0;
    for (FileSystemEntry* e : std::as_const(m_rows))
        changes += targetSet.contains(e) ? 0 : 1;
    for (FileSystemEntry* e : target)
        changes += currentSet.contains(e) ? 0 : 1;

    if (m_rows.isEmpty() || target.isEmpty() || changes > kGranularLimit) {
        beginResetModel();
        m_rows = target;
        endResetModel();
    } else {
        for (qsizetype i = m_rows.size() - 1; i >= 0; --i) {
            if (targetSet.contains(m_rows.at(i)))
                continue;
            beginRemoveRows({}, static_cast<int>(i), static_cast<int>(i));
            m_rows.removeAt(i);
            endRemoveRows();
        }
        for (qsizetype i = 0; i < target.size(); ++i) {
            if (currentSet.contains(target.at(i)))
                continue;
            const int pos = static_cast<int>(qMin(i, m_rows.size()));
            beginInsertRows({}, pos, pos);
            m_rows.insert(pos, target.at(i));
            endInsertRows();
        }
        for (qsizetype i = 0; i < target.size(); ++i) {
            if (m_rows.at(i) == target.at(i))
                continue;
            const qsizetype from = m_rows.indexOf(target.at(i), i + 1);
            if (from < 0)
                continue;
            beginMoveRows({}, static_cast<int>(from), static_cast<int>(from), {}, static_cast<int>(i));
            m_rows.move(from, i);
            endMoveRows();
        }
    }
    if (count() != oldCount)
        Q_EMIT countChanged();
}

// ---- Sizes ----

void FileSystemModel::startDirectorySize() {
    if (m_sizeCancel)
        m_sizeCancel->store(true);
    m_sizeCancel.reset();
    const bool local = !isSearchListing() && m_listUrl.isLocalFile();
    if (!local) {
        if (!m_directorySizeFormatted.isEmpty()) {
            m_directorySizeFormatted.clear();
            Q_EMIT directorySizeChanged();
        }
        return;
    }
    // Walked on a worker thread rather than with KIO::directorySize: that
    // lists every subfolder as its own job, so sizing a big folder would
    // hold all of kio_file's workers and stall copies and moves meanwhile.
    auto cancel = std::make_shared<std::atomic_bool>(false);
    m_sizeCancel = cancel;
    const QString root = m_listUrl.toLocalFile();
    auto* watcher = new QFutureWatcher<qint64>(this);
    connect(watcher, &QFutureWatcher<qint64>::finished, this, [this, watcher, cancel] {
        watcher->deleteLater();
        const qint64 total = watcher->result();
        if (cancel->load() || cancel != m_sizeCancel || total < 0)
            return;
        const QString formatted = format::size(total);
        if (m_directorySizeFormatted != formatted) {
            m_directorySizeFormatted = formatted;
            Q_EMIT directorySizeChanged();
        }
    });
    watcher->setFuture(QtConcurrent::run([root, cancel] {
        qint64 total = 0;
        QDirIterator it(root, QDir::Files | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            if (cancel->load())
                return qint64(-1);
            const QFileInfo info = it.nextFileInfo();
            if (!info.isSymLink())
                total += info.size();
        }
        return total;
    }));
}

// Fills in "N items" for folders, per the folder-count preference.
void FileSystemModel::countFolders(const QList<FileSystemEntry*>& entries) {
    const int mode = format::folderCountMode();
    if (mode == 0)
        return;
    QList<QPointer<FileSystemEntry>> targets;
    QStringList dirs;
    for (FileSystemEntry* e : entries) {
        if (!e->isDir() || e->localPath().isEmpty())
            continue;
        if (mode == 1 && e->item().isOnRemoteStorage())
            continue;
        targets.append(e);
        dirs.append(e->localPath());
    }
    if (dirs.isEmpty())
        return;
    auto* watcher = new QFutureWatcher<QList<int>>(this);
    connect(watcher, &QFutureWatcher<QList<int>>::finished, this, [watcher, targets] {
        watcher->deleteLater();
        const QList<int> counts = watcher->result();
        for (qsizetype i = 0; i < targets.size() && i < counts.size(); ++i) {
            if (!targets.at(i) || counts.at(i) < 0)
                continue;
            targets.at(i)->setFolderCount(counts.at(i) == 1 ? QStringLiteral("1 item") : QStringLiteral("%1 items").arg(counts.at(i)));
        }
    });
    watcher->setFuture(QtConcurrent::run([dirs] {
        QList<int> counts;
        counts.reserve(dirs.size());
        for (const QString& dir : dirs) {
            const QDir d(dir);
            counts.append(d.exists() ? static_cast<int>(d.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System).size()) : -1);
        }
        return counts;
    }));
}

// ---- QAbstractListModel ----

int FileSystemModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : count();
}

QVariant FileSystemModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    FileSystemEntry* e = m_rows.at(index.row());
    switch (role) {
    case EntryRole:
        return QVariant::fromValue(e);
    case Qt::DisplayRole:
    case NameRole:
        return e->name();
    case PathRole:
        return e->path();
    case IsDirRole:
        return e->isDir();
    case SizeRole:
        return e->size();
    case SizeFormattedRole:
        return e->formattedSize();
    case MimeTypeRole:
        return e->mimeType();
    case MimeDescriptionRole:
        return e->mimeDescription();
    case DateModifiedRole:
        return e->lastModified();
    case DateModifiedFormattedRole:
        return e->formattedDate();
    case PermissionsRole:
        return e->permissions();
    case OwnerRole:
        return e->owner();
    case IsImageRole:
        return e->isImage();
    case IsHiddenRole:
        return e->isHidden();
    case DepthRole:
        return e->depth();
    case ExpandedRole:
        return e->expanded();
    default:
        return {};
    }
}

QHash<int, QByteArray> FileSystemModel::roleNames() const {
    return {
        { EntryRole, "modelData" },
        { NameRole, "name" },
        { PathRole, "path" },
        { IsDirRole, "isDir" },
        { SizeRole, "size" },
        { SizeFormattedRole, "sizeFormatted" },
        { MimeTypeRole, "mimeType" },
        { MimeDescriptionRole, "mimeDescription" },
        { DateModifiedRole, "dateModified" },
        { DateModifiedFormattedRole, "dateModifiedFormatted" },
        { PermissionsRole, "permissions" },
        { OwnerRole, "owner" },
        { IsImageRole, "isImage" },
        { IsHiddenRole, "isHidden" },
        { DepthRole, "depth" },
        { ExpandedRole, "expanded" },
    };
}

} // namespace atlas
