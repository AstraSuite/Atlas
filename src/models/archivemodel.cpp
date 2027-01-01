#include "archivemodel.hpp"

#include <KIO/CopyJob>
#include <KIO/ListJob>
#include <KIO/UDSEntry>
#include <KProtocolManager>
#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QTemporaryDir>

namespace atlas {

namespace {

// The KIO protocol that reads archives of path's type ("zip", "tar",
// "sevenz", "ar"), or empty when no installed worker does.
QString protocolFor(const QString& path) {
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(path);
    QStringList names { mime.name() };
    names += mime.allAncestors();
    for (const QString& name : std::as_const(names)) {
        const QString protocol = KProtocolManager::protocolForArchiveMimetype(name);
        if (!protocol.isEmpty())
            return protocol;
    }
    return {};
}

// "name", then "name (1)", "name (2)"... until nothing in dir has it, and
// nothing in taken either.
QString freeName(const QDir& dir, const QString& name, const QStringList& taken = {}) {
    const auto used = [&](const QString& n) { return dir.exists(n) || taken.contains(n); };
    if (!used(name))
        return name;
    const QFileInfo info(name);
    // Keep compound suffixes (.tar.gz) after the number.
    const QString base = info.completeSuffix().isEmpty() ? name : info.baseName();
    const QString suffix = info.completeSuffix().isEmpty() ? QString() : QLatin1Char('.') + info.completeSuffix();
    for (int i = 1;; ++i) {
        const QString candidate = QStringLiteral("%1 (%2)%3").arg(base).arg(i).arg(suffix);
        if (!used(candidate))
            return candidate;
    }
}

// The folder to extract a whole archive into: its name without the
// archive's extension.
QString folderNameFor(const QString& path) {
    QString name = QFileInfo(path).fileName();
    for (const QString& ext : { QStringLiteral(".tar.gz"), QStringLiteral(".tar.bz2"), QStringLiteral(".tar.xz"), QStringLiteral(".tar.zst") }) {
        if (name.endsWith(ext, Qt::CaseInsensitive)) {
            name.chop(ext.size());
            return name;
        }
    }
    return QFileInfo(path).completeBaseName();
}

} // namespace

ArchiveModel::ArchiveModel() = default;
ArchiveModel::~ArchiveModel() = default;

bool ArchiveModel::canOpen(const QString& path) {
    return QFileInfo(path).isFile() && !protocolFor(path).isEmpty();
}

QUrl ArchiveModel::rootUrl() const {
    QUrl url;
    url.setScheme(m_protocol);
    url.setPath(m_path + QLatin1Char('/'));
    return url;
}

QUrl ArchiveModel::entryUrl(const QString& entryPath) const {
    QUrl url = rootUrl();
    url.setPath(url.path() + entryPath);
    return url;
}

void ArchiveModel::setPath(const QString& path) {
    if (m_path == path)
        return;
    m_path = path;
    Q_EMIT pathChanged();
    load();
}

void ArchiveModel::setFolder(const QString& folder) {
    if (m_folder == folder)
        return;
    m_folder = folder;
    Q_EMIT folderChanged();
    showFolder();
}

void ArchiveModel::setError(const QString& error) {
    if (m_error == error)
        return;
    m_error = error;
    Q_EMIT errorStringChanged();
}

void ArchiveModel::load() {
    const int generation = ++m_generation;
    m_listing.clear();
    m_totalFiles = 0;
    m_totalSize = 0;
    setError({});
    if (!m_folder.isEmpty()) {
        m_folder.clear();
        Q_EMIT folderChanged();
    }
    showFolder();
    Q_EMIT listed();
    if (m_path.isEmpty())
        return;
    m_protocol = protocolFor(m_path);
    if (m_protocol.isEmpty()) {
        setError(tr("Browsing archives needs kio-extras."));
        return;
    }
    m_loading = true;
    Q_EMIT loadingChanged();

    auto* job = KIO::listRecursive(rootUrl(), KIO::HideProgressInfo, KIO::ListJob::ListFlag::IncludeHidden);
    auto listing = std::make_shared<Listing>();
    auto files = std::make_shared<int>(0);
    auto bytes = std::make_shared<qint64>(0);
    connect(job, &KIO::ListJob::entries, this, [listing, files, bytes](KIO::Job*, const KIO::UDSEntryList& list) {
        for (const KIO::UDSEntry& uds : list) {
            // Recursive listings name entries by their path from the root.
            const QString entryPath = uds.stringValue(KIO::UDSEntry::UDS_NAME);
            if (entryPath.isEmpty() || entryPath == QLatin1String("."))
                continue;
            Entry e;
            e.entryPath = entryPath;
            e.name = entryPath.section(QLatin1Char('/'), -1);
            e.isDir = uds.isDir();
            e.size = e.isDir ? 0 : uds.numberValue(KIO::UDSEntry::UDS_SIZE, 0);
            const qint64 mtime = uds.numberValue(KIO::UDSEntry::UDS_MODIFICATION_TIME, -1);
            if (mtime >= 0)
                e.date = QDateTime::fromSecsSinceEpoch(mtime);
            if (!e.isDir) {
                ++*files;
                *bytes += e.size;
            }
            const QString parent = entryPath.contains(QLatin1Char('/')) ? entryPath.section(QLatin1Char('/'), 0, -2) : QString();
            (*listing)[parent].append(e);
        }
    });
    connect(job, &KJob::result, this, [this, job, listing, files, bytes, generation] {
        // A newer archive was opened meanwhile.
        if (generation != m_generation)
            return;
        // Folders some archives only imply through their files' paths.
        const QStringList parents = listing->keys();
        for (const QString& parent : parents) {
            QString child = parent;
            while (!child.isEmpty()) {
                const QString up = child.contains(QLatin1Char('/')) ? child.section(QLatin1Char('/'), 0, -2) : QString();
                QList<Entry>& siblings = (*listing)[up];
                if (std::none_of(siblings.cbegin(), siblings.cend(), [&](const Entry& e) { return e.entryPath == child; }))
                    siblings.append({ child.section(QLatin1Char('/'), -1), child, true, 0, {} });
                child = up;
            }
        }
        for (QList<Entry>& entries : *listing) {
            std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
                if (a.isDir != b.isDir)
                    return a.isDir;
                return QString::localeAwareCompare(a.name, b.name) < 0;
            });
        }
        m_listing = *listing;
        m_totalFiles = *files;
        m_totalSize = *bytes;
        setError(job->error() ? job->errorString() : QString());
        m_loading = false;
        Q_EMIT loadingChanged();
        showFolder();
        Q_EMIT listed();
    });
}

void ArchiveModel::showFolder() {
    const int oldCount = count();
    beginResetModel();
    m_rows = m_listing.value(m_folder);
    endResetModel();
    if (count() != oldCount)
        Q_EMIT countChanged();
}

void ArchiveModel::enter(const QString& name) {
    setFolder(m_folder.isEmpty() ? name : m_folder + QLatin1Char('/') + name);
}

void ArchiveModel::up() {
    const int slash = m_folder.lastIndexOf(QLatin1Char('/'));
    setFolder(slash < 0 ? QString() : m_folder.left(slash));
}

void ArchiveModel::copyQueue(QList<QPair<QUrl, QUrl>> queue, std::function<void(const QString&)> done) {
    if (queue.isEmpty()) {
        done({});
        return;
    }
    const auto [from, to] = queue.takeFirst();
    auto* job = KIO::copyAs(from, to, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, [this, job, queue, done] {
        if (job->error())
            done(job->errorString());
        else
            copyQueue(queue, done);
    });
}

void ArchiveModel::extract(const QStringList& entries, const QString& destDir) {
    if (m_extracting || m_path.isEmpty() || m_protocol.isEmpty())
        return;
    QDir dest(destDir);
    if (!dest.exists() && !QDir().mkpath(destDir)) {
        Q_EMIT extractFailed(tr("Could not create %1.").arg(destDir));
        return;
    }

    QList<QPair<QUrl, QUrl>> queue;
    QString destination = destDir;
    QStringList wanted = entries;
    const QList<Entry> top = m_listing.value(QString());
    if (wanted.isEmpty()) {
        if (top.size() == 1 && top.constFirst().isDir) {
            // An archive of one folder extracts as that folder, not inside
            // another of the same name.
            const QString name = freeName(dest, top.constFirst().name);
            queue.append({ entryUrl(top.constFirst().entryPath), QUrl::fromLocalFile(dest.filePath(name)) });
            destination = dest.filePath(name);
        } else {
            const QString name = freeName(dest, folderNameFor(m_path));
            queue.append({ rootUrl(), QUrl::fromLocalFile(dest.filePath(name)) });
            destination = dest.filePath(name);
        }
    } else {
        QStringList taken;
        for (const QString& entryPath : std::as_const(wanted)) {
            // Nothing is overwritten: clashes get a numbered name.
            const QString name = freeName(dest, entryPath.section(QLatin1Char('/'), -1), taken);
            taken.append(name);
            queue.append({ entryUrl(entryPath), QUrl::fromLocalFile(dest.filePath(name)) });
        }
    }

    const int count = static_cast<int>(queue.size());
    m_extracting = true;
    Q_EMIT extractingChanged();
    copyQueue(queue, [this, destination, count](const QString& error) {
        m_extracting = false;
        Q_EMIT extractingChanged();
        if (error.isEmpty())
            Q_EMIT extracted(destination, count);
        else
            Q_EMIT extractFailed(error);
    });
}

void ArchiveModel::openEntry(const QString& entryPath) {
    // One folder per run, removed when Atlas quits.
    static QTemporaryDir scratch(QDir::temp().filePath(QStringLiteral("atlas-archive-XXXXXX")));
    if (!scratch.isValid() || m_path.isEmpty() || m_protocol.isEmpty())
        return;
    // A folder per open, so two files of the same name don't collide; the
    // scratch folder above cleans it up.
    QTemporaryDir perOpen(scratch.filePath(QStringLiteral("XXXXXX")));
    if (!perOpen.isValid())
        return;
    perOpen.setAutoRemove(false);
    const QString target = QDir(perOpen.path()).filePath(entryPath.section(QLatin1Char('/'), -1));
    copyQueue({ { entryUrl(entryPath), QUrl::fromLocalFile(target) } }, [this, target](const QString& error) {
        if (error.isEmpty())
            Q_EMIT entryReady(target);
        else
            Q_EMIT extractFailed(error);
    });
}

int ArchiveModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : count();
}

QVariant ArchiveModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Entry& e = m_rows.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return e.name;
    case EntryPathRole:
        return e.entryPath;
    case IsDirRole:
        return e.isDir;
    case SizeRole:
        return e.size;
    case DateRole:
        return e.date;
    case IconNameRole:
        return e.isDir ? QStringLiteral("inode-directory") : QMimeDatabase().mimeTypeForFile(e.name, QMimeDatabase::MatchExtension).iconName();
    default:
        return {};
    }
}

QHash<int, QByteArray> ArchiveModel::roleNames() const {
    return {
        { NameRole, "name" },
        { EntryPathRole, "entryPath" },
        { IsDirRole, "isDir" },
        { SizeRole, "size" },
        { DateRole, "date" },
        { IconNameRole, "iconName" },
    };
}

} // namespace atlas
