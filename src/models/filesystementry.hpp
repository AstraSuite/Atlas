#pragma once

// One row of a FileSystemModel: a KFileItem with the properties the views
// bind to. Every property notifies, so a delegate holding modelData sees a
// file change in place (size, date, thumbnail) without a row reset.

#include <KFileItem>
#include <QDateTime>
#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class FileSystemEntry : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Rows come from FileSystemModel")

    Q_PROPERTY(QString name READ name NOTIFY entryChanged)
    // A local path when the file is on disk, otherwise the KIO URL
    // (trash:/..., sftp://...).
    Q_PROPERTY(QString path READ path NOTIFY entryChanged)
    Q_PROPERTY(QUrl url READ url NOTIFY entryChanged)
    // The file on disk, when there is one (a trashed file's copy in
    // Trash/files); empty for remote files.
    Q_PROPERTY(QString localPath READ localPath NOTIFY entryChanged)
    Q_PROPERTY(bool isDir READ isDir NOTIFY entryChanged)
    Q_PROPERTY(bool isSymLink READ isSymLink NOTIFY entryChanged)
    Q_PROPERTY(QString symLinkTarget READ symLinkTarget NOTIFY entryChanged)
    Q_PROPERTY(qint64 size READ size NOTIFY entryChanged)
    Q_PROPERTY(QString formattedSize READ formattedSize NOTIFY entryChanged)
    Q_PROPERTY(QString mimeType READ mimeType NOTIFY entryChanged)
    Q_PROPERTY(QString mimeDescription READ mimeDescription NOTIFY entryChanged)
    Q_PROPERTY(QString iconName READ iconName NOTIFY entryChanged)
    // image://icon URL for the entry, by the freedesktop convention (icons::forItem).
    Q_PROPERTY(QString iconSource READ iconSource NOTIFY entryChanged)
    Q_PROPERTY(QDateTime lastModified READ lastModified NOTIFY entryChanged)
    Q_PROPERTY(QString formattedDate READ formattedDate NOTIFY entryChanged)
    Q_PROPERTY(QString permissions READ permissions NOTIFY entryChanged)
    Q_PROPERTY(QString owner READ owner NOTIFY entryChanged)
    Q_PROPERTY(QString group READ group NOTIFY entryChanged)
    Q_PROPERTY(QString suffix READ suffix NOTIFY entryChanged)
    Q_PROPERTY(bool isHidden READ isHidden NOTIFY entryChanged)
    Q_PROPERTY(bool isReadOnly READ isReadOnly NOTIFY entryChanged)
    Q_PROPERTY(bool isWritable READ isWritable NOTIFY entryChanged)
    Q_PROPERTY(bool isImage READ isImage NOTIFY entryChanged)
    Q_PROPERTY(bool isAudio READ isAudio NOTIFY entryChanged)
    Q_PROPERTY(bool isVideo READ isVideo NOTIFY entryChanged)
    Q_PROPERTY(bool isText READ isText NOTIFY entryChanged)
    Q_PROPERTY(bool hasThumbnail READ hasThumbnail NOTIFY entryChanged)
    // Bumped whenever the file changes, for image cache-busting.
    Q_PROPERTY(int revision READ revision NOTIFY entryChanged)
    Q_PROPERTY(QString originalPath READ originalPath NOTIFY entryChanged)
    Q_PROPERTY(QString deletionTime READ deletionTime NOTIFY entryChanged)
    Q_PROPERTY(bool isTrashItem READ isTrashItem NOTIFY entryChanged)
    Q_PROPERTY(int depth READ depth NOTIFY treeChanged)
    Q_PROPERTY(bool expanded READ expanded NOTIFY treeChanged)

public:
    FileSystemEntry(const KFileItem& item, const QUrl& dirUrl, QObject* parent);

    [[nodiscard]] const KFileItem& item() const { return m_item; }
    void setItem(const KFileItem& item);
    [[nodiscard]] QUrl dirUrl() const { return m_dirUrl; }

    [[nodiscard]] QString name() const { return m_item.name(); }
    [[nodiscard]] QString path() const { return m_path; }
    [[nodiscard]] QUrl url() const { return m_item.url(); }
    [[nodiscard]] QString localPath() const { return m_localPath; }
    [[nodiscard]] bool isDir() const { return m_item.isDir(); }
    [[nodiscard]] bool isSymLink() const { return m_item.isLink(); }
    [[nodiscard]] QString symLinkTarget() const { return m_item.linkDest(); }
    [[nodiscard]] qint64 size() const { return m_item.isDir() ? 0 : static_cast<qint64>(m_item.size()); }
    [[nodiscard]] QString formattedSize() const;
    [[nodiscard]] QString mimeType() const { return m_mimeType; }
    [[nodiscard]] QString mimeDescription() const { return m_item.mimeComment(); }
    [[nodiscard]] QString iconName() const { return m_item.iconName(); }
    [[nodiscard]] QString iconSource() const;
    [[nodiscard]] QDateTime lastModified() const { return m_item.time(KFileItem::ModificationTime); }
    [[nodiscard]] QString formattedDate() const;
    [[nodiscard]] QString permissions() const;
    [[nodiscard]] QString owner() const { return m_item.user(); }
    [[nodiscard]] QString group() const { return m_item.group(); }
    [[nodiscard]] QString suffix() const;
    [[nodiscard]] bool isHidden() const { return m_item.isHidden(); }
    [[nodiscard]] bool isReadOnly() const { return !m_item.isWritable(); }
    [[nodiscard]] bool isWritable() const { return m_item.isWritable(); }
    [[nodiscard]] bool isImage() const { return m_mimeType.startsWith(QLatin1String("image/")); }
    [[nodiscard]] bool isAudio() const { return m_mimeType.startsWith(QLatin1String("audio/")); }
    [[nodiscard]] bool isVideo() const { return m_mimeType.startsWith(QLatin1String("video/")); }
    [[nodiscard]] bool isText() const;
    [[nodiscard]] bool hasThumbnail() const;
    [[nodiscard]] int revision() const { return m_revision; }
    [[nodiscard]] QString originalPath() const;
    [[nodiscard]] QString deletionTime() const;
    [[nodiscard]] QDateTime deletionDate() const;
    [[nodiscard]] bool isTrashItem() const;
    [[nodiscard]] int depth() const { return m_depth; }
    [[nodiscard]] bool expanded() const { return m_expanded; }

    void setTreeState(int depth, bool expanded);
    // "12 items" for folders, filled in off the GUI thread.
    void setFolderCount(const QString& text);

Q_SIGNALS:
    void entryChanged();
    void treeChanged();

private:
    void updateDerived();

    KFileItem m_item;
    QUrl m_dirUrl;
    QString m_path;
    QString m_localPath;
    QString m_mimeType;
    QString m_folderCount;
    int m_revision = 0;
    int m_depth = 0;
    bool m_expanded = false;
};

} // namespace atlas
