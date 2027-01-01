#pragma once

// MediaTools: ffmpeg and ImageMagick conversions for the Media Tools menu.

#include "util/singleton.hpp"

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class MediaTools : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(MediaTools)

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(bool ffmpegAvailable READ ffmpegAvailable CONSTANT)
    Q_PROPERTY(bool imageMagickAvailable READ imageMagickAvailable CONSTANT)

public:
    enum Kind { Image, Video, Audio, Unknown };
    Q_ENUM(Kind)

    [[nodiscard]] bool busy() const { return m_busy; }
    [[nodiscard]] QString statusText() const { return m_statusText; }
    [[nodiscard]] bool ffmpegAvailable() const;
    [[nodiscard]] bool imageMagickAvailable() const;

    Q_INVOKABLE void clipVideo(const QString& source, double startSeconds, double endSeconds);
    Q_INVOKABLE void convertMedia(const QString& source, const QString& format);
    Q_INVOKABLE void rotateMedia(const QString& source, int degrees);
    Q_INVOKABLE void flipMedia(const QString& source, bool horizontal);
    Q_INVOKABLE void circleCrop(const QString& source);
    Q_INVOKABLE void setAspectRatio(const QString& source, int ratioW, int ratioH, bool crop);
    Q_INVOKABLE int kindFor(const QString& source) const;
    Q_INVOKABLE QStringList formatsFor(const QString& source);
    Q_INVOKABLE QString durationFor(const QString& source) const;

Q_SIGNALS:
    void busyChanged();
    void statusTextChanged();

private:
    MediaTools() = default;
    void setBusy(bool busy);
    void setStatus(const QString& text);
    bool imageMagickHandles(const QString& source);
    void runProcess(const QString& tool, const QString& description, const QStringList& args, const QString& output);

    bool m_busy = false;
    QString m_statusText;
    QHash<QString, bool> m_imHandleCache;
};

} // namespace atlas
