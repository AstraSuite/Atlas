#include "mediatools.hpp"

#include "services/tasklog.hpp"
#include "util/paths.hpp"
#include "util/process.hpp"
#include "util/qthelpers.hpp"

#include <QFileInfo>
#include <QMimeDatabase>
#include <QProcess>

namespace atlas {

namespace {

const QStringList kImageFormats = { QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("webp"), QStringLiteral("avif"),
    QStringLiteral("bmp"), QStringLiteral("tiff"), QStringLiteral("gif") };

MediaTools::Kind kindOf(const QString& source) {
    if (source.isEmpty() || !QFileInfo::exists(source))
        return MediaTools::Unknown;
    static const QMimeDatabase db;
    const QString mime = db.mimeTypeForFile(source).name();
    if (mime.startsWith(QLatin1String("image/")))
        return MediaTools::Image;
    if (mime.startsWith(QLatin1String("video/")))
        return MediaTools::Video;
    if (mime.startsWith(QLatin1String("audio/")))
        return MediaTools::Audio;
    return MediaTools::Unknown;
}

QStringList audioCodecArgs(const QString& ext) {
    if (ext == QLatin1String("webm") || ext == QLatin1String("opus"))
        return { QStringLiteral("-c:a"), QStringLiteral("libopus"), QStringLiteral("-b:a"), QStringLiteral("128k") };
    if (ext == QLatin1String("ogg"))
        return { QStringLiteral("-c:a"), QStringLiteral("libvorbis"), QStringLiteral("-q:a"), QStringLiteral("5") };
    if (ext == QLatin1String("mp3") || ext == QLatin1String("avi"))
        return { QStringLiteral("-c:a"), QStringLiteral("libmp3lame"), QStringLiteral("-q:a"), QStringLiteral("2") };
    if (ext == QLatin1String("flac"))
        return { QStringLiteral("-c:a"), QStringLiteral("flac") };
    if (ext == QLatin1String("wav"))
        return { QStringLiteral("-c:a"), QStringLiteral("pcm_s16le") };
    return { QStringLiteral("-c:a"), QStringLiteral("aac"), QStringLiteral("-b:a"), QStringLiteral("192k") };
}

QStringList videoCodecArgs(const QString& ext) {
    if (ext == QLatin1String("webm"))
        return { QStringLiteral("-c:v"), QStringLiteral("libvpx-vp9"), QStringLiteral("-crf"), QStringLiteral("34"), QStringLiteral("-b:v"), QStringLiteral("0") };
    if (ext == QLatin1String("avi"))
        return { QStringLiteral("-c:v"), QStringLiteral("mpeg4"), QStringLiteral("-q:v"), QStringLiteral("4") };
    return { QStringLiteral("-c:v"), QStringLiteral("libx264"), QStringLiteral("-crf"), QStringLiteral("20"), QStringLiteral("-preset"),
        QStringLiteral("veryfast"), QStringLiteral("-pix_fmt"), QStringLiteral("yuv420p") };
}

QString ffmpeg() {
    return process::find(QStringLiteral("ffmpeg"));
}

QString imageMagickBinary() {
    static const QString cached = [] {
        const QString magick = process::find(QStringLiteral("magick"));
        return magick.isEmpty() ? process::find(QStringLiteral("convert")) : magick;
    }();
    return cached;
}

int makeEven(int v) {
    return v % 2 == 0 ? v : v - 1;
}

// "base (tag).ext" next to the source, numbered until it is free.
QString uniqueOutputPath(const QString& source, const QString& tag, const QString& ext) {
    const QFileInfo info(source);
    const QString dir = info.absolutePath();
    const QString base = info.completeBaseName();
    const auto name = [&](int counter) {
        QString n = tag.isEmpty() ? base : QStringLiteral("%1 (%2)").arg(base, tag);
        if (counter > 1)
            n += QStringLiteral(" %1").arg(counter);
        return n + QLatin1Char('.') + ext;
    };
    int counter = 1;
    QString candidate = name(counter);
    while (paths::exists(dir + QLatin1Char('/') + candidate))
        candidate = name(++counter);
    return dir + QLatin1Char('/') + candidate;
}

QSize videoDimensions(const QString& path) {
    const QString ffprobe = process::find(QStringLiteral("ffprobe"));
    if (ffprobe.isEmpty() || path.isEmpty() || !QFileInfo::exists(path))
        return {};
    const auto r = process::run(ffprobe,
        { QStringLiteral("-v"), QStringLiteral("error"), QStringLiteral("-select_streams"), QStringLiteral("v:0"), QStringLiteral("-show_entries"),
            QStringLiteral("stream=width,height"), QStringLiteral("-of"), QStringLiteral("csv=s=x:p=0"), path },
        5000);
    const QString first = r.out.trimmed().split(QLatin1Char(',')).value(0);
    const QStringList wh = first.split(QLatin1Char('x'));
    if (wh.size() != 2)
        return {};
    const QSize size(wh[0].toInt(), wh[1].toInt());
    return size.isValid() && !size.isEmpty() ? size : QSize();
}

QString outputExt(const QString& source) {
    const QString ext = QFileInfo(source).suffix().toLower();
    if (!ext.isEmpty())
        return ext;
    return kindOf(source) == MediaTools::Image ? QStringLiteral("png") : QStringLiteral("mp4");
}

void addTask(bool success, const QString& message) {
    TaskLog::instance()->add(success, message);
}

} // namespace

bool MediaTools::ffmpegAvailable() const {
    return !ffmpeg().isEmpty();
}

bool MediaTools::imageMagickAvailable() const {
    return !imageMagickBinary().isEmpty();
}

void MediaTools::setBusy(bool busy) {
    if (m_busy == busy)
        return;
    m_busy = busy;
    Q_EMIT busyChanged();
}

void MediaTools::setStatus(const QString& text) {
    if (m_statusText == text)
        return;
    m_statusText = text;
    Q_EMIT statusTextChanged();
}

// Whether ImageMagick can read source (svg, pdf, heic, dds, ...), cached per
// extension.
bool MediaTools::imageMagickHandles(const QString& source) {
    if (source.isEmpty() || !QFileInfo(source).isFile())
        return false;
    const QString suffix = QFileInfo(source).suffix().toLower();
    const QString key = suffix.isEmpty() ? paths::cleanPath(source) : QLatin1Char('.') + suffix;
    const auto cached = m_imHandleCache.constFind(key);
    if (cached != m_imHandleCache.cend())
        return *cached;
    const QString magick = imageMagickBinary();
    bool handled = false;
    if (magick.endsWith(QLatin1String("magick"))) {
        handled = process::run(magick, { QStringLiteral("identify"), QStringLiteral("-ping"), source }, 3000).ok();
    } else if (!magick.isEmpty()) {
        const QString identify = process::find(QStringLiteral("identify"));
        handled = !identify.isEmpty() && process::run(identify, { QStringLiteral("-ping"), source }, 3000).ok();
    }
    m_imHandleCache.insert(key, handled);
    return handled;
}

void MediaTools::runProcess(const QString& tool, const QString& description, const QStringList& args, const QString& output) {
    if (m_busy)
        return;
    if (tool.isEmpty()) {
        addTask(false, description + QStringLiteral(" failed - required tool not found"));
        return;
    }
    setBusy(true);
    setStatus(description);
    auto* proc = new QProcess(this);
    proc->setStandardInputFile(QProcess::nullDevice());
    const auto finish = [this, proc, description, output](bool ran) {
        proc->deleteLater();
        setBusy(false);
        setStatus({});
        const bool success = ran && proc->exitStatus() == QProcess::NormalExit && proc->exitCode() == 0 && QFileInfo::exists(output);
        addTask(success, success ? QStringLiteral("%1 - saved as %2").arg(description, QFileInfo(output).fileName()) : description + QStringLiteral(" failed"));
    };
    connect(proc, &QProcess::finished, this, [finish] { finish(true); });
    connect(proc, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart)
            finish(false);
    });
    proc->start(tool, args);
}

void MediaTools::clipVideo(const QString& source, double start, double end) {
    if (start < 0 || end <= start) {
        addTask(false, QStringLiteral("Invalid clip range"));
        return;
    }
    const QString suffix = QFileInfo(source).suffix();
    const QString ext = suffix.toLower();
    const QString output = uniqueOutputPath(source, QStringLiteral("clipped"), suffix);
    QStringList args = { QStringLiteral("-y"), QStringLiteral("-ss"), QString::number(start, 'f', 3), QStringLiteral("-i"), source,
        QStringLiteral("-t"), QString::number(end - start, 'f', 3) };
    if (kindOf(source) != Audio)
        args << videoCodecArgs(ext);
    args << audioCodecArgs(ext) << output;
    runProcess(ffmpeg(), QStringLiteral("Clipping %1").arg(QFileInfo(source).fileName()), args, output);
}

void MediaTools::convertMedia(const QString& source, const QString& format) {
    const QString fmt = format.toLower();
    const QString description = QStringLiteral("Converting %1 to %2").arg(QFileInfo(source).fileName(), format);
    switch (kindOf(source)) {
    case Video: {
        const QString output = uniqueOutputPath(source, {}, fmt);
        QStringList args = { QStringLiteral("-y"), QStringLiteral("-i"), source };
        if (fmt == QLatin1String("gif"))
            args << QStringLiteral("-an") << QStringLiteral("-vf") << QStringLiteral("fps=12,scale=480:-1:flags=lanczos");
        else
            args << videoCodecArgs(fmt) << audioCodecArgs(fmt);
        args << output;
        runProcess(ffmpeg(), description, args, output);
        return;
    }
    case Audio: {
        const QString output = uniqueOutputPath(source, {}, fmt);
        QStringList args = { QStringLiteral("-y"), QStringLiteral("-i"), source, QStringLiteral("-vn") };
        args << audioCodecArgs(fmt) << output;
        runProcess(ffmpeg(), description, args, output);
        return;
    }
    default: {
        // Images and anything else ImageMagick can read.
        if (!imageMagickHandles(source)) {
            addTask(false, QStringLiteral("Unsupported file type for conversion"));
            return;
        }
        if (imageMagickBinary().isEmpty()) {
            addTask(false, QStringLiteral("ImageMagick not found - install it to convert images"));
            return;
        }
        const QString output = uniqueOutputPath(source, {}, fmt);
        QStringList args = { source };
        if (fmt == QLatin1String("jpg") || fmt == QLatin1String("jpeg")) {
            // JPEG has no alpha channel: flatten transparency onto white.
            args << QStringLiteral("-background") << QStringLiteral("white") << QStringLiteral("-alpha") << QStringLiteral("remove")
                 << QStringLiteral("-quality") << QStringLiteral("92");
        } else if (fmt == QLatin1String("webp")) {
            args << QStringLiteral("-quality") << QStringLiteral("90");
        }
        args << output;
        runProcess(imageMagickBinary(), description, args, output);
        return;
    }
    }
}

void MediaTools::rotateMedia(const QString& source, int degrees) {
    QString filter;
    if (degrees == 90)
        filter = QStringLiteral("transpose=1");
    else if (degrees == 270 || degrees == -90)
        filter = QStringLiteral("transpose=2");
    else if (degrees == 180)
        filter = QStringLiteral("transpose=1,transpose=1");
    else {
        addTask(false, QStringLiteral("Unsupported rotation angle"));
        return;
    }
    const QString ext = outputExt(source);
    const QString output = uniqueOutputPath(source, QStringLiteral("rotated"), ext);
    QStringList args = { QStringLiteral("-y"), QStringLiteral("-i"), source, QStringLiteral("-vf"), filter };
    if (kindOf(source) != Image)
        args << videoCodecArgs(ext) << QStringLiteral("-an");
    args << output;
    runProcess(ffmpeg(), QStringLiteral("Rotating %1").arg(QFileInfo(source).fileName()), args, output);
}

void MediaTools::flipMedia(const QString& source, bool horizontal) {
    const QString ext = outputExt(source);
    const QString output = uniqueOutputPath(source, horizontal ? QStringLiteral("flipped") : QStringLiteral("mirrored"), ext);
    QStringList args = { QStringLiteral("-y"), QStringLiteral("-i"), source, QStringLiteral("-vf"), horizontal ? QStringLiteral("hflip") : QStringLiteral("vflip") };
    if (kindOf(source) != Image)
        args << videoCodecArgs(ext) << audioCodecArgs(ext);
    args << output;
    runProcess(ffmpeg(), QStringLiteral("%1 %2").arg(horizontal ? QStringLiteral("Flipping") : QStringLiteral("Mirroring"), QFileInfo(source).fileName()), args, output);
}

void MediaTools::circleCrop(const QString& source) {
    const QString output = uniqueOutputPath(source, QStringLiteral("circle"), QStringLiteral("png"));
    const QStringList args = { QStringLiteral("-y"), QStringLiteral("-i"), source, QStringLiteral("-vf"),
        QStringLiteral("format=rgba,geq=r='r(X,Y)':g='g(X,Y)':b='b(X,Y)':a='255*lt(hypot(X-W/2\\,Y-H/2)\\,min(W,H)/2)'"), output };
    runProcess(ffmpeg(), QStringLiteral("Circle cropping %1").arg(QFileInfo(source).fileName()), args, output);
}

void MediaTools::setAspectRatio(const QString& source, int ratioW, int ratioH, bool crop) {
    if (ratioW <= 0 || ratioH <= 0) {
        addTask(false, QStringLiteral("Invalid aspect ratio"));
        return;
    }
    const bool isImage = kindOf(source) == Image;
    QSize dims;
    if (isImage) {
        dims = native::imageSize(source);
        if (!dims.isValid() || dims.isEmpty())
            dims = videoDimensions(source);
    } else {
        dims = videoDimensions(source);
    }
    if (!dims.isValid() || dims.isEmpty()) {
        addTask(false, QStringLiteral("Could not determine media dimensions"));
        return;
    }
    const double iw = dims.width();
    const double ih = dims.height();
    const double ratio = static_cast<double>(ratioW) / ratioH;
    int w, h;
    if (iw / ih > ratio) {
        w = makeEven(static_cast<int>(ih * ratio));
        h = makeEven(static_cast<int>(ih));
    } else {
        w = makeEven(static_cast<int>(iw));
        h = makeEven(static_cast<int>(iw / ratio));
    }
    const QString filter = crop ? QStringLiteral("crop=%1:%2").arg(w).arg(h)
                                : QStringLiteral("scale=%1:%2:force_original_aspect_ratio=decrease,pad=%1:%2:(ow-iw)/2:(oh-ih)/2:%3")
                                      .arg(w)
                                      .arg(h)
                                      .arg(isImage ? QStringLiteral("black@0.0") : QStringLiteral("black"));
    QString ext = QFileInfo(source).suffix().toLower();
    if (ext.isEmpty() || !isImage)
        ext = isImage ? QStringLiteral("png") : QStringLiteral("mp4");
    const QString output = uniqueOutputPath(source, crop ? QStringLiteral("cropped") : QStringLiteral("padded"), ext);
    QStringList args = { QStringLiteral("-y"), QStringLiteral("-i"), source, QStringLiteral("-vf"), filter };
    if (!isImage)
        args << videoCodecArgs(ext) << audioCodecArgs(ext);
    args << output;
    runProcess(ffmpeg(), QStringLiteral("Setting %1 to %2:%3").arg(QFileInfo(source).fileName()).arg(ratioW).arg(ratioH), args, output);
}

int MediaTools::kindFor(const QString& source) const {
    return kindOf(source);
}

QStringList MediaTools::formatsFor(const QString& source) {
    if (source.isEmpty() || !QFileInfo::exists(source))
        return {};
    const Kind kind = kindOf(source);
    // Don't offer targets whose converting backend is missing.
    if ((kind == Video || kind == Audio) && !ffmpegAvailable())
        return {};
    if ((kind == Image || kind == Unknown) && !imageMagickAvailable())
        return {};
    switch (kind) {
    case Image:
        return kImageFormats;
    case Video:
        return { QStringLiteral("mp4"), QStringLiteral("webm"), QStringLiteral("mkv"), QStringLiteral("mov"), QStringLiteral("gif") };
    case Audio:
        return { QStringLiteral("mp3"), QStringLiteral("wav"), QStringLiteral("ogg"), QStringLiteral("flac"), QStringLiteral("m4a"), QStringLiteral("opus") };
    default:
        return imageMagickHandles(source) ? kImageFormats : QStringList {};
    }
}

QString MediaTools::durationFor(const QString& source) const {
    const QString ffprobe = process::find(QStringLiteral("ffprobe"));
    if (ffprobe.isEmpty() || source.isEmpty() || !QFileInfo::exists(source))
        return {};
    const auto r = process::run(ffprobe,
        { QStringLiteral("-v"), QStringLiteral("error"), QStringLiteral("-show_entries"), QStringLiteral("format=duration"), QStringLiteral("-of"),
            QStringLiteral("default=noprint_wrappers=1:nokey=1"), source },
        5000);
    bool ok = false;
    const double secs = r.out.trimmed().toDouble(&ok);
    if (!ok || secs <= 0)
        return {};
    const qint64 total = qRound64(secs);
    const qint64 h = total / 3600, m = (total % 3600) / 60, s = total % 60;
    if (h > 0)
        return QStringLiteral("%1:%2:%3").arg(h).arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
    return QStringLiteral("%1:%2").arg(m).arg(s, 2, 10, QLatin1Char('0'));
}

} // namespace atlas
