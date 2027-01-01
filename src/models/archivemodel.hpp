#pragma once

// ArchiveModel: the entries of one folder inside an archive (zip, tar and
// its compressed kinds, 7z, ar) for the embedded archive viewer. It reads
// them through KIO's archive worker from kio-extras, so archive support is
// there exactly when kio-extras is installed.

#include <QAbstractListModel>
#include <QDateTime>
#include <QPointer>
#include <QUrl>
#include <QHash>
#include <QList>
#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>

namespace atlas {

class ArchiveModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    // The folder being shown, relative to the archive's root ("" for it).
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY folderChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool extracting READ extracting NOTIFY extractingChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(int totalFiles READ totalFiles NOTIFY listed)
    Q_PROPERTY(qint64 totalSize READ totalSize NOTIFY listed)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        EntryPathRole,
        IsDirRole,
        SizeRole,
        DateRole,
        IconNameRole,
    };

    struct Entry {
        QString name;
        QString entryPath;
        bool isDir = false;
        qint64 size = 0;
        QDateTime date;
    };
    // Folder path -> its entries, folders first.
    using Listing = QHash<QString, QList<Entry>>;

    ArchiveModel();
    ~ArchiveModel() override;

    [[nodiscard]] QString path() const { return m_path; }
    void setPath(const QString& path);
    [[nodiscard]] QString folder() const { return m_folder; }
    void setFolder(const QString& folder);
    [[nodiscard]] bool loading() const { return m_loading; }
    [[nodiscard]] bool extracting() const { return m_extracting; }
    [[nodiscard]] QString errorString() const { return m_error; }
    [[nodiscard]] int count() const { return static_cast<int>(m_rows.size()); }
    [[nodiscard]] int totalFiles() const { return m_totalFiles; }
    [[nodiscard]] qint64 totalSize() const { return m_totalSize; }

    // Whether an installed KIO worker reads path (FileViewers asks for QML).
    static bool canOpen(const QString& path);
    Q_INVOKABLE void enter(const QString& name);
    Q_INVOKABLE void up();
    // Extracts entries (paths inside the archive) into destDir, or the whole
    // archive into a new folder named after it when entries is empty.
    // Existing files are never overwritten: clashes get " (1)" and so on.
    Q_INVOKABLE void extract(const QStringList& entries, const QString& destDir);
    // Extracts one file to a scratch folder that lasts as long as Atlas,
    // for opening it in its app; entryReady() gives its path.
    Q_INVOKABLE void openEntry(const QString& entryPath);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void pathChanged();
    void folderChanged();
    void loadingChanged();
    void extractingChanged();
    void errorStringChanged();
    void countChanged();
    void listed();
    // Where the entries went, and how many there were.
    void extracted(const QString& destination, int count);
    void extractFailed(const QString& error);
    void entryReady(const QString& localPath);

private:
    void load();
    void showFolder();
    void setError(const QString& error);
    // The archive's root as a KIO URL, e.g. zip:/home/me/a.zip/.
    [[nodiscard]] QUrl rootUrl() const;
    [[nodiscard]] QUrl entryUrl(const QString& entryPath) const;
    // Copies each source to its target, one after another, then calls done
    // with an error message or an empty string.
    void copyQueue(QList<QPair<QUrl, QUrl>> queue, std::function<void(const QString&)> done);

    QString m_path;
    QString m_folder;
    bool m_loading = false;
    bool m_extracting = false;
    QString m_error;
    Listing m_listing;
    QList<Entry> m_rows;
    int m_totalFiles = 0;
    qint64 m_totalSize = 0;
    QString m_protocol;
    int m_generation = 0;
};

} // namespace atlas
