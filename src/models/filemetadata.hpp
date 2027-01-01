#pragma once

// FileMetadata: everything the properties dialog and preview panel show for
// one file. Basic details come from KFileItem (so trash:/ and remote
// locations work too); media, photo and document details come from
// KFileMetaData's extractors, off the UI thread.

#include <KFileItem>
#include <QDateTime>
#include <QObject>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class FileMetadata : public QObject {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(QString name READ name NOTIFY metadataChanged)
    Q_PROPERTY(qint64 size READ size NOTIFY metadataChanged)
    Q_PROPERTY(QString formattedSize READ formattedSize NOTIFY metadataChanged)
    Q_PROPERTY(bool isDir READ isDir NOTIFY metadataChanged)
    Q_PROPERTY(bool isSymLink READ isSymLink NOTIFY metadataChanged)
    Q_PROPERTY(QString symLinkTarget READ symLinkTarget NOTIFY metadataChanged)
    Q_PROPERTY(bool isImage READ isImage NOTIFY metadataChanged)
    Q_PROPERTY(bool isVideo READ isVideo NOTIFY metadataChanged)
    Q_PROPERTY(bool isAudio READ isAudio NOTIFY metadataChanged)
    Q_PROPERTY(QString thumbnailPath READ thumbnailPath NOTIFY metadataChanged)
    Q_PROPERTY(QString mimeType READ mimeType NOTIFY metadataChanged)
    Q_PROPERTY(QString mimeDescription READ mimeDescription NOTIFY metadataChanged)
    Q_PROPERTY(QString permissions READ permissions NOTIFY metadataChanged)
    Q_PROPERTY(QString owner READ owner NOTIFY metadataChanged)
    Q_PROPERTY(QString group READ group NOTIFY metadataChanged)
    Q_PROPERTY(QString formattedCreated READ formattedCreated NOTIFY metadataChanged)
    Q_PROPERTY(QString formattedModified READ formattedModified NOTIFY metadataChanged)
    Q_PROPERTY(QString formattedAccessed READ formattedAccessed NOTIFY metadataChanged)
    Q_PROPERTY(int itemCount READ itemCount NOTIFY metadataChanged)
    Q_PROPERTY(int imageWidth READ imageWidth NOTIFY metadataChanged)
    Q_PROPERTY(int imageHeight READ imageHeight NOTIFY metadataChanged)
    Q_PROPERTY(QString imageDimensions READ imageDimensions NOTIFY metadataChanged)
    Q_PROPERTY(QString md5 READ md5 NOTIFY checksumsChanged)
    Q_PROPERTY(QString sha1 READ sha1 NOTIFY checksumsChanged)
    Q_PROPERTY(QString sha256 READ sha256 NOTIFY checksumsChanged)
    Q_PROPERTY(bool checksumsLoading READ checksumsLoading NOTIFY checksumsChanged)
    Q_PROPERTY(int octalPermissions READ octalPermissions NOTIFY metadataChanged)
    Q_PROPERTY(QString audioTitle READ audioTitle NOTIFY metadataChanged)
    Q_PROPERTY(QString audioArtist READ audioArtist NOTIFY metadataChanged)
    Q_PROPERTY(QString audioAlbum READ audioAlbum NOTIFY metadataChanged)
    Q_PROPERTY(QString durationFormatted READ durationFormatted NOTIFY metadataChanged)
    Q_PROPERTY(QDateTime lastModified READ lastModified NOTIFY metadataChanged)
    Q_PROPERTY(qint64 lastModifiedMs READ lastModifiedMs NOTIFY metadataChanged)
    Q_PROPERTY(bool hasMediaDetails READ hasMediaDetails NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QString videoDimensions READ videoDimensions NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QString videoCodecName READ videoCodecName NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QString audioCodecName READ audioCodecName NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QString frameRate READ frameRate NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QString bitRate READ bitRate NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QString copyright READ copyright NOTIFY mediaDetailsChanged)
    Q_PROPERTY(QVariantList mediaDetails READ mediaDetails NOTIFY mediaDetailsChanged)

public:
    explicit FileMetadata(QObject* parent = nullptr);

    [[nodiscard]] QString path() const { return m_path; }
    void setPath(const QString& path);

    [[nodiscard]] QString name() const { return m_name; }
    [[nodiscard]] qint64 size() const { return m_size; }
    [[nodiscard]] QString formattedSize() const { return m_formattedSize; }
    [[nodiscard]] bool isDir() const { return m_isDir; }
    [[nodiscard]] bool isSymLink() const { return m_isSymLink; }
    [[nodiscard]] QString symLinkTarget() const { return m_symLinkTarget; }
    [[nodiscard]] bool isImage() const { return m_mimeType.startsWith(QLatin1String("image/")); }
    [[nodiscard]] bool isVideo() const { return m_mimeType.startsWith(QLatin1String("video/")); }
    [[nodiscard]] bool isAudio() const { return m_mimeType.startsWith(QLatin1String("audio/")); }
    [[nodiscard]] QString thumbnailPath() const { return m_thumbnailPath; }
    [[nodiscard]] QString mimeType() const { return m_mimeType; }
    [[nodiscard]] QString mimeDescription() const { return m_mimeDescription; }
    [[nodiscard]] QString permissions() const { return m_permissions; }
    [[nodiscard]] QString owner() const { return m_owner; }
    [[nodiscard]] QString group() const { return m_group; }
    [[nodiscard]] QString formattedCreated() const { return m_formattedCreated; }
    [[nodiscard]] QString formattedModified() const { return m_formattedModified; }
    [[nodiscard]] QString formattedAccessed() const { return m_formattedAccessed; }
    [[nodiscard]] int itemCount() const { return m_itemCount; }
    [[nodiscard]] int imageWidth() const { return m_imageWidth; }
    [[nodiscard]] int imageHeight() const { return m_imageHeight; }
    [[nodiscard]] QString imageDimensions() const;
    [[nodiscard]] QString md5() const { return m_md5; }
    [[nodiscard]] QString sha1() const { return m_sha1; }
    [[nodiscard]] QString sha256() const { return m_sha256; }
    [[nodiscard]] bool checksumsLoading() const { return m_checksumsLoading; }
    [[nodiscard]] int octalPermissions() const { return m_octalPermissions; }
    [[nodiscard]] QString audioTitle() const { return m_media.title; }
    [[nodiscard]] QString audioArtist() const { return m_media.artist; }
    [[nodiscard]] QString audioAlbum() const { return m_media.album; }
    [[nodiscard]] QString durationFormatted() const { return m_media.duration; }
    [[nodiscard]] QDateTime lastModified() const { return m_lastModified; }
    [[nodiscard]] qint64 lastModifiedMs() const { return m_lastModified.isValid() ? m_lastModified.toMSecsSinceEpoch() : 0; }
    [[nodiscard]] bool hasMediaDetails() const { return !m_media.rows.isEmpty(); }
    [[nodiscard]] QString videoDimensions() const { return m_media.videoDimensions; }
    [[nodiscard]] QString videoCodecName() const { return m_media.videoCodec; }
    [[nodiscard]] QString audioCodecName() const { return m_media.audioCodec; }
    [[nodiscard]] QString frameRate() const { return m_media.frameRate; }
    [[nodiscard]] QString bitRate() const { return m_media.bitRate; }
    [[nodiscard]] QString copyright() const { return m_media.copyright; }
    [[nodiscard]] QVariantList mediaDetails() const { return m_media.rows; }

    Q_INVOKABLE void reload();
    Q_INVOKABLE void calculateChecksums();
    Q_INVOKABLE bool applyPermissions(int userRead, int userWrite, int userExec, int groupRead, int groupWrite, int groupExec, int otherRead,
        int otherWrite, int otherExec, bool recursive);
    // Sets (or, when blank, removes) a photo's EXIF comment, through exiv2.
    Q_INVOKABLE bool setComment(const QString& comment);

    struct Media {
        QVariantList rows;
        QString title, artist, album, duration;
        QString videoDimensions, videoCodec, audioCodec, frameRate, bitRate, copyright;
    };

Q_SIGNALS:
    void pathChanged();
    void metadataChanged();
    void checksumsChanged();
    void mediaDetailsChanged();

private:
    void applyItem(const KFileItem& item);
    void clear();
    void extract();

    QString m_path;
    QString m_name;
    qint64 m_size = 0;
    QString m_formattedSize;
    bool m_isDir = false;
    bool m_isSymLink = false;
    QString m_symLinkTarget;
    QString m_thumbnailPath;
    QString m_mimeType;
    QString m_mimeDescription;
    QString m_permissions;
    QString m_owner;
    QString m_group;
    QString m_formattedCreated;
    QString m_formattedModified;
    QString m_formattedAccessed;
    int m_itemCount = 0;
    int m_imageWidth = 0;
    int m_imageHeight = 0;
    QString m_md5;
    QString m_sha1;
    QString m_sha256;
    bool m_checksumsLoading = false;
    int m_octalPermissions = 0755;
    QDateTime m_lastModified;
    Media m_media;
    QString m_localPath;
    // Bumped per reload so slow work for an old path is dropped.
    quint64 m_generation = 0;
};

} // namespace atlas
