#include "thumbnailprovider.hpp"

#include "util/paths.hpp"

#include <KFileItem>
#include <KIO/PreviewJob>
#include <QCache>
#include <QCoreApplication>
#include <QMutex>
#include <QQuickTextureFactory>

namespace atlas::core {

namespace {

// Recently shown previews, so scrolling back is instant.
QCache<QString, QImage> s_cache(400);
QMutex s_cacheMutex;

const QStringList& plugins() {
    static const QStringList all = KIO::PreviewJob::availablePlugins();
    return all;
}

} // namespace

ThumbnailResponse::ThumbnailResponse(const QString& id, const QSize& requestedSize)
    : m_id(id)
    , m_requestedSize(requestedSize) {
    // KIO jobs need the GUI thread's event loop.
    moveToThread(QCoreApplication::instance()->thread());
    QMetaObject::invokeMethod(this, &ThumbnailResponse::start, Qt::QueuedConnection);
}

void ThumbnailResponse::start() {
    if (m_done)
        return;
    QString location = m_id;
    if (const qsizetype q = location.lastIndexOf(QLatin1String("?t=")); q >= 0)
        location.truncate(q);
    const int size = qBound(32, qMax(m_requestedSize.width(), m_requestedSize.height()), 1024);
    const QString key = m_id + QLatin1Char('@') + QString::number(size);
    {
        QMutexLocker lock(&s_cacheMutex);
        if (const QImage* cached = s_cache.object(key)) {
            finish(*cached);
            return;
        }
    }
    const QUrl url = paths::toUrl(location);
    if (!url.isValid()) {
        finish({});
        return;
    }
    KFileItem item(url);
    m_job = new KIO::PreviewJob({ item }, QSize(size, size), &plugins());
    m_job->setUiDelegate(nullptr);
    m_job->setScaleType(KIO::PreviewJob::ScaledAndCached);
    // Atlas's own size limit (Settings > Thumbnails) already applied.
    if (url.isLocalFile())
        m_job->setIgnoreMaximumSize(true);
    connect(m_job, &KIO::PreviewJob::generated, this, [this, key](const KFileItem&, const QImage& preview) {
        if (!preview.isNull()) {
            QMutexLocker lock(&s_cacheMutex);
            s_cache.insert(key, new QImage(preview), 1);
        }
        finish(preview);
    });
    connect(m_job, &KIO::PreviewJob::failed, this, [this] { finish({}); });
    connect(m_job, &KJob::result, this, [this] { finish(m_image); });
    m_job->start();
}

void ThumbnailResponse::finish(const QImage& image) {
    if (m_done)
        return;
    m_done = true;
    m_image = image;
    Q_EMIT finished();
}

void ThumbnailResponse::cancel() {
    QMetaObject::invokeMethod(this, [this] {
        if (m_job)
            m_job->kill(KJob::Quietly);
        finish({});
    }, Qt::QueuedConnection);
}

QQuickTextureFactory* ThumbnailResponse::textureFactory() const {
    return m_image.isNull() ? nullptr : QQuickTextureFactory::textureFactoryForImage(m_image);
}

QQuickImageResponse* ThumbnailImageProvider::requestImageResponse(const QString& id, const QSize& requestedSize) {
    return new ThumbnailResponse(id, requestedSize);
}

} // namespace atlas::core
