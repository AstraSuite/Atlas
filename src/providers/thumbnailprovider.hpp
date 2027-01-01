#pragma once

// image://thumb/<path or URL>[?t=<cache-buster>]: previews from KIO's
// thumbnailers (every kio-extras / ffmpegthumbs / KDE Gear thumbnailer
// installed), stored in the shared freedesktop thumbnail cache.

#include <QImage>
#include <QPointer>
#include <QQuickAsyncImageProvider>

namespace KIO {
class PreviewJob;
}

namespace atlas::core {

class ThumbnailResponse : public QQuickImageResponse {
    Q_OBJECT
public:
    ThumbnailResponse(const QString& id, const QSize& requestedSize);

    [[nodiscard]] QQuickTextureFactory* textureFactory() const override;
    void cancel() override;

private:
    void start();
    void finish(const QImage& image);

    QString m_id;
    QSize m_requestedSize;
    QImage m_image;
    QPointer<KIO::PreviewJob> m_job;
    bool m_done = false;
};

class ThumbnailImageProvider : public QQuickAsyncImageProvider {
public:
    QQuickImageResponse* requestImageResponse(const QString& id, const QSize& requestedSize) override;
};

} // namespace atlas::core
