#include "fileutils.hpp"

#include "util/format.hpp"
#include "util/icons.hpp"
#include "util/paths.hpp"
#include "util/qthelpers.hpp"

#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QStorageInfo>

namespace atlas {

namespace {

QString mimeFor(const QString& path) {
    static const QMimeDatabase db;
    return db.mimeTypeForFile(path).name();
}

bool mimeStartsWith(const QString& path, QLatin1String prefix) {
    return !path.isEmpty() && mimeFor(path).startsWith(prefix);
}

} // namespace

QString FileUtils::home() const {
    return paths::home();
}
QString FileUtils::pictures() const {
    return paths::userDir(QStringLiteral("XDG_PICTURES_DIR"), QStringLiteral("Pictures"));
}
QString FileUtils::videos() const {
    return paths::userDir(QStringLiteral("XDG_VIDEOS_DIR"), QStringLiteral("Videos"));
}
QString FileUtils::documents() const {
    return paths::userDir(QStringLiteral("XDG_DOCUMENTS_DIR"), QStringLiteral("Documents"));
}
QString FileUtils::downloads() const {
    return paths::userDir(QStringLiteral("XDG_DOWNLOAD_DIR"), QStringLiteral("Downloads"));
}
QString FileUtils::music() const {
    return paths::userDir(QStringLiteral("XDG_MUSIC_DIR"), QStringLiteral("Music"));
}
QString FileUtils::desktop() const {
    return paths::userDir(QStringLiteral("XDG_DESKTOP_DIR"), QStringLiteral("Desktop"));
}

QString FileUtils::formatSize(qint64 bytes) const {
    return format::size(bytes);
}

QString FileUtils::formatDateTime(const QDateTime& dt, int fmt) const {
    if (!dt.isValid())
        return {};
    return format::msecs(dt.toMSecsSinceEpoch(), fmt);
}

bool FileUtils::shouldThumbnail(bool isImage, bool isVideo, qint64 size) const {
    return format::shouldThumbnail(isImage, isVideo, size);
}

QString FileUtils::shortenHome(const QString& path) const {
    return paths::shortenHome(path);
}

QString FileUtils::toLocalFile(const QUrl& url) const {
    return paths::fromString(url.toString());
}

QString FileUtils::baseName(const QString& path) const {
    return path.isEmpty() ? QString() : paths::fileName(path);
}

QVariantList FileUtils::describePaths(const QStringList& list) const {
    QVariantList out;
    for (const QString& path : list) {
        const QFileInfo info(path);
        if (!info.exists())
            continue;
        const qint64 modified = info.lastModified().toMSecsSinceEpoch();
        const QDateTime created = info.birthTime();
        const QDateTime accessed = info.lastRead();
        const QString canonical = info.canonicalFilePath();
        out.append(QVariantMap {
            { QStringLiteral("path"), paths::cleanPath(canonical.isEmpty() ? path : canonical) },
            { QStringLiteral("name"), paths::fileName(path) },
            { QStringLiteral("isDir"), info.isDir() },
            { QStringLiteral("modified"), modified },
            { QStringLiteral("created"), created.isValid() ? created.toMSecsSinceEpoch() : modified },
            { QStringLiteral("accessed"), accessed.isValid() ? accessed.toMSecsSinceEpoch() : modified },
        });
    }
    return out;
}

QString FileUtils::freeSpaceFor(const QString& path) const {
    if (path.isEmpty() || paths::isRemote(path))
        return {};
    const QStorageInfo storage(path);
    if (!storage.isValid())
        return {};
    return format::size(storage.bytesAvailable());
}

QVariantList FileUtils::templates() const {
    QDir dir(paths::templates());
    const QFileInfoList files = dir.entryInfoList(QDir::Files, QDir::Name);
    QVariantList out;
    for (const QFileInfo& info : files) {
        if (out.size() >= 50)
            break;
        const QString mime = mimeFor(info.absoluteFilePath());
        QString glyph = QStringLiteral("description");
        if (mime.startsWith(QLatin1String("image/")))
            glyph = QStringLiteral("image");
        else if (mime.startsWith(QLatin1String("audio/")))
            glyph = QStringLiteral("music_note");
        else if (mime.startsWith(QLatin1String("video/")))
            glyph = QStringLiteral("movie");
        else if (mime.contains(QLatin1String("shellscript")) || mime.contains(QLatin1String("executable")))
            glyph = QStringLiteral("terminal");
        else if (mime.contains(QLatin1String("spreadsheet")) || mime.contains(QLatin1String("csv")))
            glyph = QStringLiteral("table");
        else if (mime.contains(QLatin1String("presentation")))
            glyph = QStringLiteral("slideshow");
        else if (mime.contains(QLatin1String("pdf")))
            glyph = QStringLiteral("picture_as_pdf");
        out.append(QVariantMap { { QStringLiteral("name"), info.fileName() }, { QStringLiteral("path"), info.absoluteFilePath() },
            { QStringLiteral("icon"), glyph } });
    }
    return out;
}

bool FileUtils::isImage(const QString& path) const {
    return mimeStartsWith(path, QLatin1String("image/"));
}
bool FileUtils::isVideo(const QString& path) const {
    return mimeStartsWith(path, QLatin1String("video/"));
}
bool FileUtils::isAudio(const QString& path) const {
    return mimeStartsWith(path, QLatin1String("audio/"));
}

QString FileUtils::iconForName(const QString& name, const QString& fallback) const {
    return icons::forName(name, fallback);
}

QString FileUtils::iconForFile(const QString& name, bool isDir, const QString& mimeType) const {
    return icons::forFile(name, isDir, mimeType);
}

QString FileUtils::mimeTypeForFile(const QString& path) const {
    return mimeFor(path);
}

QString FileUtils::expandPath(const QString& input, const QString& currentDir) const {
    return paths::expandPath(input, currentDir);
}

QVariantList FileUtils::getPathSuggestions(const QString& input, const QString& currentDir) const {
    const QString trimmed = input.trimmed();
    const QString homeDir = paths::home();
    const QString defaultDir = currentDir.isEmpty() ? homeDir : currentDir;
    if (paths::isRemote(trimmed) || (trimmed.isEmpty() && paths::isRemote(defaultDir)))
        return {};

    QString displayPrefix, searchDir, filter;
    if (trimmed.isEmpty()) {
        searchDir = defaultDir;
    } else if (trimmed == QLatin1String("~") || trimmed == QLatin1String("~/")) {
        displayPrefix = QStringLiteral("~/");
        searchDir = homeDir;
    } else if (trimmed.startsWith(QLatin1String("~/")) || trimmed.contains(QLatin1Char('/'))) {
        const qsizetype last = trimmed.lastIndexOf(QLatin1Char('/'));
        displayPrefix = trimmed.left(last + 1);
        searchDir = paths::expandPath(displayPrefix, currentDir);
        filter = trimmed.mid(last + 1);
    } else if (trimmed.startsWith(QLatin1Char('~'))) {
        displayPrefix = QStringLiteral("~/");
        searchDir = homeDir;
        filter = trimmed.mid(1);
    } else {
        searchDir = defaultDir;
        filter = trimmed;
    }

    const QFileInfoList entries = QDir(searchDir).entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    QVariantList results;
    for (const QFileInfo& info : entries) {
        if (results.size() >= 30)
            break;
        const QString name = info.fileName();
        if (!filter.isEmpty() && !name.startsWith(filter, Qt::CaseInsensitive))
            continue;
        const bool isDir = info.isDir();
        const QString slash = isDir ? QStringLiteral("/") : QString();
        results.append(QVariantMap {
            { QStringLiteral("name"), name + slash },
            { QStringLiteral("displayPath"), displayPrefix + name + slash },
            { QStringLiteral("fullPath"), info.absoluteFilePath() + slash },
            { QStringLiteral("isDir"), isDir },
            { QStringLiteral("icon"), isDir ? QStringLiteral("folder") : icons::glyphForMime(mimeFor(info.absoluteFilePath())) },
        });
    }
    return results;
}

QString FileUtils::getCompletedPath(const QString& input, const QString& currentDir) const {
    const QVariantList suggestions = getPathSuggestions(input, currentDir);
    if (suggestions.isEmpty())
        return input;
    const QString first = suggestions.first().toMap().value(QStringLiteral("displayPath")).toString();
    if (suggestions.size() == 1)
        return first;
    qsizetype common = first.size();
    for (qsizetype i = 1; i < suggestions.size(); ++i) {
        const QString other = suggestions[i].toMap().value(QStringLiteral("displayPath")).toString();
        qsizetype j = 0;
        while (j < common && j < other.size() && first[j].toLower() == other[j].toLower())
            ++j;
        common = j;
    }
    if (common > input.size())
        return first.left(common);
    return first;
}

int FileUtils::queryKeyboardModifiers() const {
    return native::queryKeyboardModifiers();
}

} // namespace atlas
