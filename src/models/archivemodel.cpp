#include "archivemodel.hpp"


#include <K7Zip>
#include <KAr>
#include <KArchive>
#include <KArchiveDirectory>
#include <KArchiveFile>
#include <KTar>
#include <KZip>
#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QPointer>
#include <QTemporaryDir>
#include <QtConcurrent>
#include <memory>

namespace atlas {

namespace {

std::unique_ptr<KArchive> archiveFor(const QString& path) {
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(path);
    if (mime.inherits(QStringLiteral("application/zip")))
        return std::make_unique<KZip>(path);
    if (mime.inherits(QStringLiteral("application/x-7z-compressed")))
        return std::make_unique<K7Zip>(path);
    if (mime.inherits(QStringLiteral("application/x-archive")))
        return std::make_unique<KAr>(path);
    static const QStringList tars {
        QStringLiteral("application/x-tar"), QStringLiteral("application/x-compressed-tar"),
        QStringLiteral("application/x-bzip-compressed-tar"), QStringLiteral("application/x-bzip2-compressed-tar"),
        QStringLiteral("application/x-xz-compressed-tar"), QStringLiteral("application/x-lzma-compressed-tar"),
        QStringLiteral("application/x-zstd-compressed-tar"),
    };
    for (const QString& name : tars) {
        if (mime.inherits(name))
            return std::make_unique<KTar>(path);
    }
    return {};
}

struct ListResult {
    ArchiveModel::Listing listing;
    int files = 0;
    qint64 size = 0;
    QString error;
};

void walk(const KArchiveDirectory* dir, const QString& prefix, ListResult& out) {
    QList<ArchiveModel::Entry> entries;
    const QStringList names = dir->entries();
    for (const QString& name : names) {
        const KArchiveEntry* entry = dir->entry(name);
        if (!entry)
            continue;
        ArchiveModel::Entry e;
        e.name = name;
        e.entryPath = prefix.isEmpty() ? name : prefix + QLatin1Char('/') + name;
        e.isDir = entry->isDirectory();
        e.date = entry->date();
        if (e.isDir) {
            walk(static_cast<const KArchiveDirectory*>(entry), e.entryPath, out);
        } else {
            e.size = static_cast<const KArchiveFile*>(entry)->size();
            ++out.files;
            out.size += e.size;
        }
        entries.append(e);
    }
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        if (a.isDir != b.isDir)
            return a.isDir;
        return QString::localeAwareCompare(a.name, b.name) < 0;
    });
    out.listing.insert(prefix, entries);
}

ListResult listArchive(const QString& path) {
    ListResult result;
    std::unique_ptr<KArchive> archive = archiveFor(path);
    if (!archive) {
        result.error = ArchiveModel::tr("This kind of archive can't be opened here.");
        return result;
    }
    if (!archive->open(QIODevice::ReadOnly)) {
        result.error = archive->errorString().isEmpty() ? ArchiveModel::tr("The archive could not be read.") : archive->errorString();
        return result;
    }
    walk(archive->directory(), QString(), result);
    return result;
}

// "name", then "name (1)", "name (2)"... until nothing in dir has it.
QString freeName(const QDir& dir, const QString& name) {
    if (!dir.exists(name))
        return name;
    const QFileInfo info(name);
    // Keep compound suffixes (.tar.gz) after the number.
    const QString base = info.completeSuffix().isEmpty() ? name : info.baseName();
    const QString suffix = info.completeSuffix().isEmpty() ? QString() : QLatin1Char('.') + info.completeSuffix();
    for (int i = 1;; ++i) {
        const QString candidate = QStringLiteral("%1 (%2)%3").arg(base).arg(i).arg(suffix);
        if (!dir.exists(candidate))
            return candidate;
    }
}

struct ExtractResult {
    QString destination;
    int count = 0;
    QString error;
};

ExtractResult extractEntries(const QString& path, const QStringList& entries, const QString& destDir) {
    ExtractResult result;
    std::unique_ptr<KArchive> archive = archiveFor(path);
    if (!archive || !archive->open(QIODevice::ReadOnly)) {
        result.error = ArchiveModel::tr("The archive could not be read.");
        return result;
    }
    QDir dest(destDir);
    if (!dest.exists() && !QDir().mkpath(destDir)) {
        result.error = ArchiveModel::tr("Could not create %1.").arg(destDir);
        return result;
    }
    // Everything goes to a scratch folder beside the destination first, then
    // is renamed into place under a free name.
    QTemporaryDir scratch(dest.filePath(QStringLiteral(".atlas-extract-XXXXXX")));
    if (!scratch.isValid()) {
        result.error = ArchiveModel::tr("Could not write to %1.").arg(destDir);
        return result;
    }
    const KArchiveDirectory* root = archive->directory();
    // An archive holding a single folder extracts as that folder, instead
    // of inside another folder of the same name.
    QStringList wanted = entries;
    if (wanted.isEmpty() && root->entries().size() == 1) {
        const KArchiveEntry* only = root->entry(root->entries().constFirst());
        if (only && only->isDirectory())
            wanted = root->entries();
    }
    if (wanted.isEmpty()) {
        // The whole archive, in a folder named after it.
        QString folderName = QFileInfo(path).fileName();
        for (const QString& ext : { QStringLiteral(".tar.gz"), QStringLiteral(".tar.bz2"), QStringLiteral(".tar.xz"), QStringLiteral(".tar.zst") }) {
            if (folderName.endsWith(ext, Qt::CaseInsensitive)) {
                folderName.chop(ext.size());
                break;
            }
        }
        if (folderName == QFileInfo(path).fileName())
            folderName = QFileInfo(path).completeBaseName();
        const QString staged = scratch.filePath(QStringLiteral("all"));
        if (!root->copyTo(staged, true)) {
            result.error = ArchiveModel::tr("Extraction failed.");
            return result;
        }
        const QString target = freeName(dest, folderName);
        if (!QDir().rename(staged, dest.filePath(target))) {
            result.error = ArchiveModel::tr("Could not move the files into %1.").arg(destDir);
            return result;
        }
        result.destination = dest.filePath(target);
        result.count = 1;
        return result;
    }
    for (const QString& entryPath : std::as_const(wanted)) {
        const KArchiveEntry* entry = root->entry(entryPath);
        if (!entry)
            continue;
        bool ok;
        QString staged;
        if (entry->isDirectory()) {
            staged = scratch.filePath(entry->name());
            ok = static_cast<const KArchiveDirectory*>(entry)->copyTo(staged, true);
        } else {
            ok = static_cast<const KArchiveFile*>(entry)->copyTo(scratch.path());
            staged = scratch.filePath(entry->name());
        }
        if (!ok || !QFileInfo::exists(staged)) {
            result.error = ArchiveModel::tr("Could not extract %1.").arg(entry->name());
            return result;
        }
        if (!QDir().rename(staged, dest.filePath(freeName(dest, entry->name())))) {
            result.error = ArchiveModel::tr("Could not move %1 into %2.").arg(entry->name(), destDir);
            return result;
        }
        ++result.count;
    }
    // One folder: point at it; several entries: at where they went.
    result.destination = wanted.size() == 1 && root->entry(wanted.constFirst()) && root->entry(wanted.constFirst())->isDirectory() && entries.isEmpty()
        ? dest.filePath(root->entry(wanted.constFirst())->name())
        : destDir;
    return result;
}

} // namespace

ArchiveModel::ArchiveModel() = default;
ArchiveModel::~ArchiveModel() = default;

bool ArchiveModel::canOpen(const QString& path) {
    return QFileInfo(path).isFile() && archiveFor(path) != nullptr;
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
    if (m_folder != QString()) {
        m_folder.clear();
        Q_EMIT folderChanged();
    }
    showFolder();
    Q_EMIT listed();
    if (m_path.isEmpty())
        return;
    m_loading = true;
    Q_EMIT loadingChanged();
    auto* watcher = new QFutureWatcher<ListResult>(this);
    connect(watcher, &QFutureWatcher<ListResult>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        // A newer archive was opened meanwhile.
        if (generation != m_generation)
            return;
        const ListResult result = watcher->result();
        m_listing = result.listing;
        m_totalFiles = result.files;
        m_totalSize = result.size;
        setError(result.error);
        m_loading = false;
        Q_EMIT loadingChanged();
        showFolder();
        Q_EMIT listed();
    });
    watcher->setFuture(QtConcurrent::run(listArchive, m_path));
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

void ArchiveModel::extract(const QStringList& entries, const QString& destDir) {
    if (m_extracting || m_path.isEmpty())
        return;
    m_extracting = true;
    Q_EMIT extractingChanged();
    auto* watcher = new QFutureWatcher<ExtractResult>(this);
    connect(watcher, &QFutureWatcher<ExtractResult>::finished, this, [this, watcher] {
        watcher->deleteLater();
        const ExtractResult result = watcher->result();
        m_extracting = false;
        Q_EMIT extractingChanged();
        if (result.error.isEmpty())
            Q_EMIT extracted(result.destination, result.count);
        else
            Q_EMIT extractFailed(result.error);
    });
    watcher->setFuture(QtConcurrent::run(extractEntries, m_path, entries, destDir));
}

void ArchiveModel::openEntry(const QString& entryPath) {
    // One folder per run, removed when Atlas quits.
    static QTemporaryDir scratch(QDir::temp().filePath(QStringLiteral("atlas-archive-XXXXXX")));
    if (!scratch.isValid() || m_path.isEmpty())
        return;
    // A folder per open, so two files of the same name don't collide.
    QTemporaryDir perOpen(scratch.filePath(QStringLiteral("XXXXXX")));
    if (!perOpen.isValid())
        return;
    // The scratch folder above cleans it up.
    perOpen.setAutoRemove(false);
    const QString dest = perOpen.path();
    auto* watcher = new QFutureWatcher<ExtractResult>(this);
    const QString name = entryPath.section(QLatin1Char('/'), -1);
    connect(watcher, &QFutureWatcher<ExtractResult>::finished, this, [this, watcher, dest, name] {
        watcher->deleteLater();
        const ExtractResult result = watcher->result();
        if (result.error.isEmpty())
            Q_EMIT entryReady(QDir(dest).filePath(name));
        else
            Q_EMIT extractFailed(result.error);
    });
    watcher->setFuture(QtConcurrent::run(extractEntries, m_path, QStringList { entryPath }, dest));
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
