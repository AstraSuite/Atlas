#include "filemetadata.hpp"

#include "util/format.hpp"
#include "util/paths.hpp"
#include "util/process.hpp"

#include <KFileMetaData/ExtractorCollection>
#include <KFileMetaData/PropertyInfo>
#include <KFileMetaData/SimpleExtractionResult>
#include <KIO/ChmodJob>
#include <KIO/StatJob>
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QPointer>
#include <QtConcurrent>

namespace atlas {

namespace {

using KFileMetaData::Property::Property;
namespace P = KFileMetaData::Property;

void appendRow(QVariantList& rows, const QString& label, const QString& value) {
    if (!value.trimmed().isEmpty())
        rows.append(QVariantMap { { QStringLiteral("label"), label }, { QStringLiteral("value"), value } });
}

QString formatDuration(qint64 ms) {
    if (ms <= 0)
        return {};
    const qint64 total = ms / 1000;
    const qint64 h = total / 3600, m = (total % 3600) / 60, s = total % 60;
    if (h > 0)
        return QStringLiteral("%1:%2:%3").arg(h).arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1:%2").arg(m).arg(s, 2, 10, QLatin1Char('0'));
}

QString formatBitRate(qint64 bps) {
    if (bps <= 0)
        return {};
    if (bps >= 1000000)
        return QStringLiteral("%1 Mbps").arg(static_cast<double>(bps) / 1e6, 0, 'f', 1);
    if (bps >= 1000)
        return QStringLiteral("%1 kbps").arg(static_cast<double>(bps) / 1e3, 0, 'f', 0);
    return QStringLiteral("%1 bps").arg(bps);
}

QString formatFrameRate(double fps) {
    if (fps <= 0)
        return {};
    if (fps == std::floor(fps))
        return QStringLiteral("%1 fps").arg(static_cast<qint64>(fps));
    return QStringLiteral("%1 fps").arg(fps, 0, 'f', 2);
}

// Friendly names for codec ids, matching what QtMultimedia showed.
QString codecDisplayName(const QString& codec) {
    static const QHash<QString, QString> names {
        { "h264", "H.264" }, { "hevc", "H.265" }, { "av1", "AV1" }, { "vp8", "VP8" }, { "vp9", "VP9" },
        { "mpeg4", "MPEG-4 Video" }, { "mpeg2video", "MPEG-2 Video" }, { "mpeg1video", "MPEG-1 Video" }, { "mjpeg", "Motion JPEG" },
        { "theora", "Theora" }, { "wmv3", "Windows Media Video" }, { "aac", "AAC" }, { "mp3", "MP3" }, { "opus", "Opus" },
        { "vorbis", "Vorbis" }, { "flac", "FLAC" }, { "alac", "ALAC" }, { "ac3", "AC-3" }, { "eac3", "E-AC-3" },
        { "wmav2", "Windows Media Audio" },
    };
    const QString c = codec.trimmed().toLower();
    if (c.isEmpty())
        return {};
    if (c.startsWith(QLatin1String("pcm_")))
        return QStringLiteral("Linear PCM");
    return names.value(c, codec.toUpper());
}

QString formatExposure(double seconds) {
    if (seconds <= 0)
        return {};
    if (seconds < 1)
        return QStringLiteral("1/%1 s").arg(qRound(1.0 / seconds));
    return QStringLiteral("%1 s").arg(seconds, 0, 'g', 3);
}

QString formatGps(double value, bool latitude) {
    const QChar hemisphere = latitude ? (value >= 0 ? QLatin1Char('N') : QLatin1Char('S')) : (value >= 0 ? QLatin1Char('E') : QLatin1Char('W'));
    return QStringLiteral("%1° %2").arg(std::abs(value), 0, 'f', 5).arg(hemisphere);
}

QString formatDate(const QVariant& value) {
    QDateTime dt = value.toDateTime();
    if (!dt.isValid())
        dt = QDateTime::fromString(value.toString(), Qt::ISODate);
    return dt.isValid() ? format::msecs(dt.toMSecsSinceEpoch()) : QString();
}

// The freedesktop thumbnail cache entry for a local file, if one exists.
QString findThumbnail(const QString& localPath) {
    if (localPath.isEmpty())
        return {};
    const QByteArray hash = QCryptographicHash::hash(QUrl::fromLocalFile(localPath).toEncoded(), QCryptographicHash::Md5).toHex();
    const QString cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/thumbnails/");
    for (const char* size : { "x-large", "large", "normal" }) {
        const QString candidate = cache + QLatin1String(size) + QLatin1Char('/') + QString::fromLatin1(hash) + QStringLiteral(".png");
        if (QFileInfo::exists(candidate))
            return candidate;
    }
    return {};
}

FileMetadata::Media extractMedia(const QString& localPath, const QString& mime) {
    FileMetadata::Media media;
    static KFileMetaData::ExtractorCollection collection;
    KFileMetaData::SimpleExtractionResult result(localPath, mime, KFileMetaData::ExtractionResult::ExtractMetaData);
    for (KFileMetaData::Extractor* extractor : collection.fetchExtractors(mime))
        extractor->extract(&result);
    const auto props = result.properties();
    const auto text = [&](Property p) { return props.value(p).toString().trimmed(); };
    const auto number = [&](Property p) { return props.value(p).toDouble(); };
    QVariantList& rows = media.rows;

    if (mime.startsWith(QLatin1String("image/"))) {
        QVariant taken = props.value(P::PhotoDateTimeOriginal);
        if (!taken.isValid())
            taken = props.value(P::ImageDateTime);
        appendRow(rows, QObject::tr("Date Taken"), formatDate(taken));
        const QString make = text(P::Manufacturer);
        QString model = text(P::Model);
        if (!make.isEmpty() && model.startsWith(make, Qt::CaseInsensitive))
            model = model.mid(make.size()).trimmed();
        appendRow(rows, QObject::tr("Camera"), QStringLiteral("%1 %2").arg(make, model).simplified());
        appendRow(rows, QObject::tr("Exposure"), formatExposure(number(P::PhotoExposureTime)));
        if (const double f = number(P::PhotoFNumber); f > 0)
            appendRow(rows, QObject::tr("Aperture"), QStringLiteral("f/%1").arg(f, 0, 'f', 1));
        if (const int iso = props.value(P::PhotoISOSpeedRatings).toInt(); iso > 0)
            appendRow(rows, QObject::tr("ISO"), QString::number(iso));
        if (const double focal = number(P::PhotoFocalLength); focal > 0) {
            const QString shown = focal == std::floor(focal) ? QString::number(static_cast<qint64>(focal)) : QString::number(focal, 'f', 1);
            appendRow(rows, QObject::tr("Focal Length"), shown + QStringLiteral(" mm"));
        }
        if (props.contains(P::PhotoFlash))
            appendRow(rows, QObject::tr("Flash"), (props.value(P::PhotoFlash).toInt() & 0x01) ? QObject::tr("Fired") : QObject::tr("Did not fire"));
        if (props.contains(P::PhotoWhiteBalance))
            appendRow(rows, QObject::tr("White Balance"), props.value(P::PhotoWhiteBalance).toInt() == 1 ? QObject::tr("Manual") : QObject::tr("Auto"));
        QStringList gps;
        if (props.contains(P::PhotoGpsLatitude))
            gps.append(formatGps(number(P::PhotoGpsLatitude), true));
        if (props.contains(P::PhotoGpsLongitude))
            gps.append(formatGps(number(P::PhotoGpsLongitude), false));
        appendRow(rows, QObject::tr("GPS Coordinates"), gps.join(QStringLiteral(", ")));
        appendRow(rows, QObject::tr("Software"), text(P::Generator));
        // Always present, so the dialog can edit it.
        rows.append(QVariantMap { { QStringLiteral("label"), QObject::tr("Comment") }, { QStringLiteral("value"), text(P::Comment) } });
        appendRow(rows, QObject::tr("Description"), text(P::Description));
        appendRow(rows, QObject::tr("Copyright"), text(P::Copyright));
        media.copyright = text(P::Copyright);
        return media;
    }

    if (mime.startsWith(QLatin1String("video/")) || mime.startsWith(QLatin1String("audio/"))) {
        media.title = text(P::Title);
        media.album = text(P::Album);
        for (Property p : { P::AlbumArtist, P::Artist, P::Performer }) {
            if (!text(p).isEmpty()) {
                media.artist = text(p);
                break;
            }
        }
        if (const int w = props.value(P::Width).toInt(), h = props.value(P::Height).toInt(); w > 0 && h > 0)
            media.videoDimensions = QStringLiteral("%1 × %2").arg(w).arg(h);
        media.duration = formatDuration(static_cast<qint64>(number(P::Duration) * 1000));
        media.videoCodec = codecDisplayName(text(P::VideoCodec));
        media.audioCodec = codecDisplayName(text(P::AudioCodec));
        media.frameRate = formatFrameRate(number(P::FrameRate));
        media.bitRate = formatBitRate(static_cast<qint64>(number(P::BitRate)));
        media.copyright = text(P::Copyright);
        appendRow(rows, QObject::tr("Title"), media.title);
        appendRow(rows, QObject::tr("Artist"), media.artist);
        appendRow(rows, QObject::tr("Album"), media.album);
        appendRow(rows, QObject::tr("Track"), text(P::TrackNumber));
        appendRow(rows, QObject::tr("Genre"), text(P::Genre));
        appendRow(rows, QObject::tr("Resolution"), media.videoDimensions);
        appendRow(rows, QObject::tr("Duration"), media.duration);
        appendRow(rows, QObject::tr("Video Codec"), media.videoCodec);
        appendRow(rows, QObject::tr("Frame Rate"), media.frameRate);
        appendRow(rows, QObject::tr("Audio Codec"), media.audioCodec);
        appendRow(rows, QObject::tr("Bit Rate"), media.bitRate);
        if (const int rate = props.value(P::SampleRate).toInt(); rate > 0)
            appendRow(rows, QObject::tr("Sample Rate"), QStringLiteral("%1 kHz").arg(rate / 1000.0, 0, 'g', 4));
        appendRow(rows, QObject::tr("Recorded"), formatDate(props.value(P::CreationDate)));
        appendRow(rows, QObject::tr("Comment"), text(P::Comment).isEmpty() ? text(P::Description) : text(P::Comment));
        appendRow(rows, QObject::tr("Copyright"), media.copyright);
        return media;
    }

    // Documents and everything else: whatever the extractors found.
    QList<Property> seen;
    for (auto it = props.constBegin(); it != props.constEnd(); ++it) {
        if (seen.contains(it.key()))
            continue;
        seen.append(it.key());
        const KFileMetaData::PropertyInfo info(it.key());
        QStringList values;
        for (const QVariant& v : props.values(it.key()))
            values.prepend(info.formatAsDisplayString(v));
        appendRow(rows, info.displayName(), values.join(QStringLiteral(", ")));
    }
    media.copyright = text(P::Copyright);
    return media;
}

} // namespace

FileMetadata::FileMetadata(QObject* parent)
    : QObject(parent) {}

QString FileMetadata::imageDimensions() const {
    return m_imageWidth > 0 && m_imageHeight > 0 ? QStringLiteral("%1 × %2").arg(m_imageWidth).arg(m_imageHeight) : QString();
}

void FileMetadata::setPath(const QString& path) {
    if (m_path == path)
        return;
    m_path = path;
    Q_EMIT pathChanged();
    reload();
}

void FileMetadata::clear() {
    m_name.clear();
    m_size = 0;
    m_formattedSize.clear();
    m_isDir = m_isSymLink = false;
    m_symLinkTarget.clear();
    m_thumbnailPath.clear();
    m_mimeType.clear();
    m_mimeDescription.clear();
    m_permissions.clear();
    m_owner.clear();
    m_group.clear();
    m_formattedCreated.clear();
    m_formattedModified.clear();
    m_formattedAccessed.clear();
    m_itemCount = 0;
    m_imageWidth = m_imageHeight = 0;
    m_octalPermissions = 0755;
    m_lastModified = {};
    m_localPath.clear();
    m_media = {};
}

void FileMetadata::reload() {
    ++m_generation;
    clear();
    if (m_path.isEmpty()) {
        Q_EMIT metadataChanged();
        Q_EMIT mediaDetailsChanged();
        return;
    }
    // Recent is Atlas's own view; recentlyused:/ would need Plasma Activities.
    if (paths::isRecent(m_path)) {
        m_name = tr("Recent");
        m_isDir = true;
        m_mimeType = QStringLiteral("inode/directory");
        Q_EMIT metadataChanged();
        Q_EMIT mediaDetailsChanged();
        return;
    }
    const QUrl url = paths::toUrl(m_path);
    if (url.isLocalFile()) {
        const QFileInfo info(url.toLocalFile());
        if (!info.exists() && !info.isSymLink()) {
            m_name = info.fileName();
            Q_EMIT metadataChanged();
            Q_EMIT mediaDetailsChanged();
            return;
        }
        applyItem(KFileItem(url));
        return;
    }
    m_name = url.fileName();
    Q_EMIT metadataChanged();
    auto* job = KIO::stat(url, KIO::StatJob::SourceSide, KIO::StatDefaultDetails | KIO::StatInode, KIO::HideProgressInfo);
    job->setUiDelegate(nullptr);
    connect(job, &KJob::result, this, [this, job, url, generation = m_generation] {
        if (generation != m_generation || job->error())
            return;
        applyItem(KFileItem(job->statResult(), url));
    });
}

void FileMetadata::applyItem(const KFileItem& item) {
    m_localPath = item.localPath();
    m_name = item.isLocalFile() && item.name().isEmpty() ? m_path : item.name();
    m_isDir = item.isDir();
    m_isSymLink = item.isLink();
    m_symLinkTarget = m_isSymLink ? item.linkDest() : QString();
    if (m_isDir) {
        m_itemCount = m_localPath.isEmpty() ? 0 : static_cast<int>(QDir(m_localPath).entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot).size());
    } else {
        m_size = static_cast<qint64>(item.size());
        m_formattedSize = format::size(m_size);
    }
    m_mimeType = item.mimetype();
    m_mimeDescription = item.mimeComment();
    m_permissions = item.permissionsString();
    m_octalPermissions = static_cast<int>(item.permissions() & 0777);
    m_owner = item.user();
    m_group = item.group();
    const auto fmt = [](const QDateTime& dt) { return dt.isValid() ? format::msecs(dt.toMSecsSinceEpoch()) : QString(); };
    m_formattedCreated = fmt(item.time(KFileItem::CreationTime));
    m_lastModified = item.time(KFileItem::ModificationTime);
    m_formattedModified = fmt(m_lastModified);
    m_formattedAccessed = fmt(item.time(KFileItem::AccessTime));
    const QString cached = findThumbnail(m_localPath);
    m_thumbnailPath = !cached.isEmpty() ? cached : (isImage() ? m_localPath : QString());
    if (isImage() && !m_localPath.isEmpty()) {
        QImageReader reader(m_localPath);
        reader.setAutoTransform(true);
        const QSize size = reader.size();
        m_imageWidth = size.width();
        m_imageHeight = size.height();
    }
    Q_EMIT metadataChanged();
    Q_EMIT mediaDetailsChanged();
    if (!m_isDir && !m_localPath.isEmpty())
        extract();
}

void FileMetadata::extract() {
    const QString localPath = m_localPath;
    const QString mime = m_mimeType;
    const quint64 generation = m_generation;
    auto future = QtConcurrent::run([localPath, mime] { return extractMedia(localPath, mime); });
    auto* watcher = new QFutureWatcher<Media>(this);
    connect(watcher, &QFutureWatcher<Media>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        if (generation != m_generation)
            return;
        m_media = watcher->result();
        Q_EMIT metadataChanged();
        Q_EMIT mediaDetailsChanged();
    });
    watcher->setFuture(future);
}

void FileMetadata::calculateChecksums() {
    if (m_localPath.isEmpty() || m_isDir || !QFileInfo::exists(m_localPath))
        return;
    m_checksumsLoading = true;
    Q_EMIT checksumsChanged();
    const QString path = m_localPath;
    const quint64 generation = m_generation;
    auto future = QtConcurrent::run([path] {
        QFile file(path);
        QStringList out;
        if (!file.open(QIODevice::ReadOnly))
            return out;
        QCryptographicHash md5(QCryptographicHash::Md5), sha1(QCryptographicHash::Sha1), sha256(QCryptographicHash::Sha256);
        while (!file.atEnd()) {
            const QByteArray chunk = file.read(1 << 16);
            md5.addData(chunk);
            sha1.addData(chunk);
            sha256.addData(chunk);
        }
        return QStringList { QString::fromLatin1(md5.result().toHex()), QString::fromLatin1(sha1.result().toHex()),
            QString::fromLatin1(sha256.result().toHex()) };
    });
    auto* watcher = new QFutureWatcher<QStringList>(this);
    connect(watcher, &QFutureWatcher<QStringList>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        m_checksumsLoading = false;
        const QStringList sums = watcher->result();
        if (generation == m_generation && sums.size() == 3) {
            m_md5 = sums.at(0);
            m_sha1 = sums.at(1);
            m_sha256 = sums.at(2);
        }
        Q_EMIT checksumsChanged();
    });
    watcher->setFuture(future);
}

bool FileMetadata::applyPermissions(int userRead, int userWrite, int userExec, int groupRead, int groupWrite, int groupExec, int otherRead,
    int otherWrite, int otherExec, bool recursive) {
    if (m_path.isEmpty())
        return false;
    int mode = 0;
    const std::pair<int, int> bits[] = { { userRead, 0400 }, { userWrite, 0200 }, { userExec, 0100 }, { groupRead, 040 }, { groupWrite, 020 },
        { groupExec, 010 }, { otherRead, 04 }, { otherWrite, 02 }, { otherExec, 01 } };
    for (const auto& [on, bit] : bits) {
        if (on)
            mode |= bit;
    }
    const QUrl url = paths::toUrl(m_path);
    if (!url.isLocalFile()) {
        KFileItem item(url);
        auto* job = KIO::chmod({ item }, mode, 0777, {}, {}, recursive, KIO::HideProgressInfo);
        job->setUiDelegate(nullptr);
        connect(job, &KJob::result, this, &FileMetadata::reload);
        return true;
    }
    const QString path = url.toLocalFile();
    const auto toPermissions = [](int m) {
        QFileDevice::Permissions p;
        const std::pair<int, QFileDevice::Permission> map[] = { { 0400, QFileDevice::ReadOwner }, { 0200, QFileDevice::WriteOwner },
            { 0100, QFileDevice::ExeOwner }, { 040, QFileDevice::ReadGroup }, { 020, QFileDevice::WriteGroup }, { 010, QFileDevice::ExeGroup },
            { 04, QFileDevice::ReadOther }, { 02, QFileDevice::WriteOther }, { 01, QFileDevice::ExeOther } };
        for (const auto& [bit, flag] : map) {
            if (m & bit)
                p |= flag;
        }
        // Qt ties the "user" bits to the owner; keep them in step.
        if (p & QFileDevice::ReadOwner)
            p |= QFileDevice::ReadUser;
        if (p & QFileDevice::WriteOwner)
            p |= QFileDevice::WriteUser;
        if (p & QFileDevice::ExeOwner)
            p |= QFileDevice::ExeUser;
        return p;
    };
    if (!recursive) {
        const bool ok = QFile::setPermissions(path, toPermissions(mode));
        reload();
        return ok;
    }
    // Folders stay traversable wherever they are readable.
    int dirMode = mode;
    for (const auto& [read, exec] : { std::pair { 0400, 0100 }, { 040, 010 }, { 04, 01 } }) {
        if (dirMode & read)
            dirMode |= exec;
    }
    auto future = QtConcurrent::run([path, filePerms = toPermissions(mode), dirPerms = toPermissions(dirMode)] {
        QFile::setPermissions(path, dirPerms);
        QDirIterator it(path, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            const QFileInfo info = it.nextFileInfo();
            if (info.isSymLink())
                continue;
            QFile::setPermissions(info.filePath(), info.isDir() ? dirPerms : filePerms);
        }
    });
    auto* watcher = new QFutureWatcher<void>(this);
    connect(watcher, &QFutureWatcher<void>::finished, this, [this, watcher] {
        watcher->deleteLater();
        reload();
    });
    watcher->setFuture(future);
    return true;
}

bool FileMetadata::setComment(const QString& comment) {
    if (m_localPath.isEmpty() || !isImage() || process::find(QStringLiteral("exiv2")).isEmpty())
        return false;
    const QString command = comment.trimmed().isEmpty() ? QStringLiteral("del Exif.Photo.UserComment")
                                                        : QStringLiteral("set Exif.Photo.UserComment charset=Ascii ") + comment;
    const bool ok = process::run(QStringLiteral("exiv2"), { QStringLiteral("-M"), command, QStringLiteral("mo"), m_localPath }, 10000).ok();
    if (ok)
        reload();
    return ok;
}

} // namespace atlas
