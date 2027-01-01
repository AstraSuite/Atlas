#include "catboxuploader.hpp"

#include "services/operationprogress.hpp"
#include "services/tasklog.hpp"
#include "util/paths.hpp"
#include "util/qthelpers.hpp"

#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QMimeDatabase>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace atlas {

namespace {

QString serviceName(bool litterbox, const QString& time) {
    if (!litterbox)
        return QStringLiteral("Catbox");
    return QStringLiteral("Litterbox (%1)").arg(time.isEmpty() ? QStringLiteral("24h") : time);
}

QHttpPart textPart(const QString& name, const QString& value) {
    QHttpPart part;
    part.setHeader(QNetworkRequest::ContentDispositionHeader, QStringLiteral("form-data; name=\"%1\"").arg(name));
    part.setBody(value.toUtf8());
    return part;
}

} // namespace

void CatboxUploader::uploadFile(const QString& filePath) {
    if (!filePath.isEmpty())
        uploadList({ filePath }, false, {});
}

void CatboxUploader::uploadFiles(const QStringList& filePaths) {
    uploadList(filePaths, false, {});
}

void CatboxUploader::uploadToLitterbox(const QString& filePath, const QString& time) {
    if (!filePath.isEmpty())
        uploadList({ filePath }, true, time);
}

void CatboxUploader::uploadFilesToLitterbox(const QStringList& filePaths, const QString& time) {
    uploadList(filePaths, true, time);
}

void CatboxUploader::setState(bool uploading, const QString& fileName, const QString& service) {
    m_isUploading = uploading;
    m_uploadProgress = 0;
    m_currentFileName = fileName;
    m_currentService = service;
    Q_EMIT isUploadingChanged();
    Q_EMIT uploadProgressChanged();
    Q_EMIT currentFileNameChanged();
    Q_EMIT currentServiceChanged();
}

void CatboxUploader::reportFailure(const QString& message, bool logged) {
    if (logged)
        TaskLog::instance()->add(false, message);
    Q_EMIT TaskLog::instance()->operationFinished(false, message);
}

void CatboxUploader::clearSharedProgress(const QString& finalStatus) {
    if (!m_ownsSharedProgress)
        return;
    m_ownsSharedProgress = false;
    OperationProgress::instance()->finish(finalStatus);
}

void CatboxUploader::uploadList(const QStringList& filePaths, bool litterbox, const QString& rawTime) {
    const QString service = serviceName(litterbox, rawTime);
    const QString time = rawTime.isEmpty() ? QStringLiteral("24h") : rawTime;
    int accepted = 0;
    for (const QString& raw : filePaths) {
        const QString path = paths::fromString(raw);
        if (path.isEmpty())
            continue;
        if (!QFileInfo(path).isFile()) {
            const QString name = QFileInfo(path).fileName().isEmpty() ? path : QFileInfo(path).fileName();
            TaskLog::instance()->add(false, QStringLiteral("Skipped %1: only existing files can be uploaded to %2").arg(name, service));
            continue;
        }
        m_queue.enqueue({ path, litterbox, time });
        ++accepted;
    }
    if (accepted == 0) {
        reportFailure(QStringLiteral("Nothing to upload to %1").arg(service), false);
        return;
    }
    m_ownsSharedProgress = true;
    auto* progress = OperationProgress::instance();
    progress->setRunning(true);
    progress->setStatusText(QStringLiteral("Preparing to upload to %1...").arg(service));
    if (!m_isUploading)
        processNext();
}

void CatboxUploader::processNext() {
    while (!m_queue.isEmpty()) {
        const Item item = m_queue.dequeue();
        const QFileInfo info(item.filePath);
        if (!info.isFile())
            continue;

        const QString fileName = info.fileName();
        const QString service = serviceName(item.litterbox, item.time);
        m_current = item;
        m_currentSize = info.size();
        m_ownsSharedProgress = true;
        setState(true, fileName, service);
        Q_EMIT uploadStarted(item.filePath);
        auto* progress = OperationProgress::instance();
        progress->setRunning(true);
        progress->setProgress(0);
        progress->setCurrentItem(fileName);
        progress->setStatusText(QStringLiteral("Uploading %1 to %2...").arg(fileName, service));

        auto* file = new QFile(item.filePath);
        if (!file->open(QIODevice::ReadOnly)) {
            delete file;
            const QString err = QStringLiteral("Failed to open file for reading");
            Q_EMIT uploadFinished(false, err, item.filePath);
            reportFailure(QStringLiteral("%1 upload failed: %2").arg(service, err), false);
            continue;
        }

        auto* multipart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
        multipart->append(textPart(QStringLiteral("reqtype"), QStringLiteral("fileupload")));
        if (item.litterbox)
            multipart->append(textPart(QStringLiteral("time"), item.time));
        QHttpPart filePart;
        static const QMimeDatabase db;
        QString mime = db.mimeTypeForFile(item.filePath).name();
        if (mime.isEmpty())
            mime = QStringLiteral("application/octet-stream");
        QString quoted = fileName;
        quoted.replace(QLatin1Char('"'), QStringLiteral("\\\""));
        filePart.setHeader(QNetworkRequest::ContentDispositionHeader,
            QStringLiteral("form-data; name=\"fileToUpload\"; filename=\"%1\"").arg(quoted));
        filePart.setHeader(QNetworkRequest::ContentTypeHeader, mime);
        filePart.setBodyDevice(file);
        file->setParent(multipart);
        multipart->append(filePart);

        QNetworkRequest request(QUrl(item.litterbox ? QStringLiteral("https://litterbox.catbox.moe/resources/internals/api.php")
                                                    : QStringLiteral("https://catbox.moe/user/api.php")));
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Mozilla/5.0 Atlas/1.0"));
        request.setTransferTimeout(600000);
        QNetworkReply* reply = m_network.post(request, multipart);
        multipart->setParent(reply);
        m_reply = reply;
        connect(reply, &QNetworkReply::uploadProgress, this, [this, reply](qint64 sent, qint64 total) {
            if (reply == m_reply)
                onProgress(sent, total);
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply] { onFinished(reply); });
        return;
    }
    m_current = {};
    m_currentSize = 0;
    setState(false, {}, {});
    clearSharedProgress({});
}

void CatboxUploader::onProgress(qint64 sent, qint64 total) {
    if (!m_isUploading)
        return;
    if (total <= 0)
        total = m_currentSize;
    if (total <= 0)
        return;
    const double progress = qBound(0.0, static_cast<double>(sent) / static_cast<double>(total), 1.0);
    m_uploadProgress = progress;
    Q_EMIT uploadProgressChanged();
    const int percent = static_cast<int>(progress * 100);
    Q_EMIT uploadProgressUpdated(progress, QStringLiteral("Uploading %1 (%2%)").arg(m_currentFileName).arg(percent));
    QString queued;
    if (m_queue.size() == 1)
        queued = QStringLiteral(", 1 more queued");
    else if (m_queue.size() > 1)
        queued = QStringLiteral(", %1 more queued").arg(m_queue.size());
    auto* shared = OperationProgress::instance();
    if (!shared->running())
        return;
    shared->setProgress(progress);
    shared->setStatusText(progress >= 1.0
            ? QStringLiteral("Waiting for %1 to process %2...%3").arg(m_currentService, m_currentFileName, queued)
            : QStringLiteral("Uploading %1 to %2 (%3%)%4").arg(m_currentFileName, m_currentService).arg(percent).arg(queued));
}

void CatboxUploader::onFinished(QNetworkReply* reply) {
    reply->deleteLater();
    if (reply != m_reply)
        return; // cancelled
    m_reply = nullptr;
    const QString name = m_currentFileName;
    const QString service = m_currentService;
    const QString filePath = m_current.filePath;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QString text = QString::fromUtf8(reply->readAll()).trimmed();

    if (reply->error() != QNetworkReply::NoError && status == 0) {
        const QString err = reply->errorString();
        Q_EMIT uploadFinished(false, err, filePath);
        reportFailure(QStringLiteral("%1 upload error for %2: %3").arg(service, name, err), true);
    } else if ((status == 200 || status == 201) && (text.startsWith(QLatin1String("http://")) || text.startsWith(QLatin1String("https://")))) {
        m_lastUrl = text;
        Q_EMIT lastUrlChanged();
        native::clipboardSetText(text);
        Q_EMIT uploadFinished(true, text, filePath);
        TaskLog::instance()->add(true, QStringLiteral("Uploaded %1 to %2").arg(name, service), text);
        Q_EMIT TaskLog::instance()->operationFinished(true, QStringLiteral("Uploaded %1 to %2: %3").arg(name, service, text));
    } else if (status == 200 || status == 201) {
        Q_EMIT uploadFinished(false, text, filePath);
        reportFailure(QStringLiteral("%1 upload failed for %2: %3").arg(service, name, text), true);
    } else {
        const QString err = QStringLiteral("HTTP %1 %2").arg(status).arg(text).trimmed();
        Q_EMIT uploadFinished(false, err, filePath);
        reportFailure(QStringLiteral("%1 upload error for %2: %3").arg(service, name, err), true);
    }
    processNext();
}

void CatboxUploader::cancelUpload() {
    m_queue.clear();
    if (QNetworkReply* reply = m_reply) {
        m_reply = nullptr;
        reply->abort();
    }
    m_current = {};
    if (m_isUploading)
        setState(false, {}, {});
    clearSharedProgress(QStringLiteral("Upload cancelled"));
}

} // namespace atlas
