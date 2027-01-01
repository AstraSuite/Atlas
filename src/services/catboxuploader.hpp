#pragma once

// Uploads files to catbox.moe, or to litterbox for temporary links, one at a
// time from a queue. The link lands on the clipboard and in the task log.

#include "util/singleton.hpp"

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QQueue>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

class QNetworkReply;

namespace atlas {

class CatboxUploader : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(CatboxUploader)

    Q_PROPERTY(bool isUploading READ isUploading NOTIFY isUploadingChanged)
    Q_PROPERTY(double uploadProgress READ uploadProgress NOTIFY uploadProgressChanged)
    Q_PROPERTY(QString currentFileName READ currentFileName NOTIFY currentFileNameChanged)
    Q_PROPERTY(QString currentService READ currentService NOTIFY currentServiceChanged)
    Q_PROPERTY(QString lastUrl READ lastUrl NOTIFY lastUrlChanged)

public:
    [[nodiscard]] bool isUploading() const { return m_isUploading; }
    [[nodiscard]] double uploadProgress() const { return m_uploadProgress; }
    [[nodiscard]] QString currentFileName() const { return m_currentFileName; }
    [[nodiscard]] QString currentService() const { return m_currentService; }
    [[nodiscard]] QString lastUrl() const { return m_lastUrl; }

    Q_INVOKABLE void uploadFile(const QString& filePath);
    Q_INVOKABLE void uploadFiles(const QStringList& filePaths);
    Q_INVOKABLE void uploadToLitterbox(const QString& filePath, const QString& time = QStringLiteral("24h"));
    Q_INVOKABLE void uploadFilesToLitterbox(const QStringList& filePaths, const QString& time = QStringLiteral("24h"));
    Q_INVOKABLE void cancelUpload();

    // Queues files for upload (FileOperations' upload actions use it too).
    void uploadList(const QStringList& filePaths, bool litterbox, const QString& time);

Q_SIGNALS:
    void isUploadingChanged();
    void uploadProgressChanged();
    void currentFileNameChanged();
    void currentServiceChanged();
    void lastUrlChanged();
    void uploadStarted(const QString& filePath);
    void uploadProgressUpdated(double progress, const QString& statusText);
    void uploadFinished(bool success, const QString& resultUrlOrError, const QString& filePath);

private:
    struct Item {
        QString filePath;
        bool litterbox = false;
        QString time;
    };

    CatboxUploader() = default;
    void setState(bool uploading, const QString& fileName, const QString& service);
    void processNext();
    void onProgress(qint64 sent, qint64 total);
    void onFinished(QNetworkReply* reply);
    void reportFailure(const QString& message, bool logged);
    void clearSharedProgress(const QString& finalStatus);

    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    bool m_isUploading = false;
    double m_uploadProgress = 0;
    QString m_currentFileName;
    QString m_currentService;
    QString m_lastUrl;
    QQueue<Item> m_queue;
    Item m_current;
    qint64 m_currentSize = 0;
    bool m_ownsSharedProgress = false;
};

} // namespace atlas
