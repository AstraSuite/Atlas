#include "qthelpers.hpp"

#include "paths.hpp"

#include <QBuffer>
#include <QClipboard>
#include <QDrag>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QStandardPaths>
#include <QProcess>
#include <QImage>
#include <QImageReader>
#include <QKeySequence>
#include <QLocale>
#include <QMimeData>
#include <QMimeDatabase>
#include <QPainter>
#include <QPixmap>
#include <QPointer>
#include <QSettings>
#include <QSurfaceFormat>
#include <QTimer>
#include <QUrl>

#include <KIO/Paste>
#include <KUrlMimeData>

namespace atlas::native {

void preApplicationSetup() {
    // Explicit 32-bit RGBA8888 surface format to avoid RGB565 colour banding.
    QSurfaceFormat format;
    format.setRedBufferSize(8);
    format.setGreenBufferSize(8);
    format.setBlueBufferSize(8);
    format.setAlphaBufferSize(8);
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);
}

static void adoptPreviousSettings() {
    QSettings target("astra-atlas", "atlas");
    if (!target.allKeys().isEmpty())
        return;

    QSettings source("prism", "prism");
    const QStringList keys = source.allKeys();
    if (keys.isEmpty())
        return;

    for (const QString& key : keys)
        target.setValue(key, source.value(key));
    target.sync();
}

// Without a platform theme (no KDE, qt6ct or GTK integration) Qt falls back
// to hicolor, which has almost no icons. Use the desktop's own theme then,
// as KDE and GNOME record it, else the first common one installed.
static bool iconThemeInstalled(const QString& name) {
    if (name.isEmpty())
        return false;
    for (const QString& base : QIcon::themeSearchPaths()) {
        if (QFileInfo::exists(base + QLatin1Char('/') + name + QStringLiteral("/index.theme")))
            return true;
    }
    return false;
}

static QString desktopIconTheme() {
    const QString kdeglobals = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, QStringLiteral("kdeglobals"));
    if (!kdeglobals.isEmpty()) {
        const QString theme = QSettings(kdeglobals, QSettings::IniFormat).value(QStringLiteral("Icons/Theme")).toString();
        if (iconThemeInstalled(theme))
            return theme;
    }
    for (const char* gtk : { "gtk-4.0/settings.ini", "gtk-3.0/settings.ini" }) {
        const QString ini = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, QLatin1String(gtk));
        if (ini.isEmpty())
            continue;
        const QString theme = QSettings(ini, QSettings::IniFormat).value(QStringLiteral("Settings/gtk-icon-theme-name")).toString();
        if (iconThemeInstalled(theme))
            return theme;
    }
    QProcess gsettings;
    gsettings.start(QStringLiteral("gsettings"), { QStringLiteral("get"), QStringLiteral("org.gnome.desktop.interface"), QStringLiteral("icon-theme") });
    if (gsettings.waitForFinished(1000) && gsettings.exitCode() == 0) {
        QString theme = QString::fromUtf8(gsettings.readAllStandardOutput()).trimmed();
        theme.remove(QLatin1Char('\''));
        if (iconThemeInstalled(theme))
            return theme;
    }
    for (const char* fallback : { "breeze", "Adwaita", "Papirus", "hicolor" }) {
        if (iconThemeInstalled(QLatin1String(fallback)))
            return QLatin1String(fallback);
    }
    return {};
}

static void ensureIconTheme() {
    const QString current = QIcon::themeName();
    if (!current.isEmpty() && current != QLatin1String("hicolor") && iconThemeInstalled(current))
        return;
    const QString theme = desktopIconTheme();
    if (!theme.isEmpty())
        QIcon::setThemeName(theme);
    // Icons missing from the theme still come from somewhere sensible.
    if (QIcon::fallbackThemeName().isEmpty() || QIcon::fallbackThemeName() == QLatin1String("hicolor")) {
        for (const char* fallback : { "breeze", "Adwaita" }) {
            if (iconThemeInstalled(QLatin1String(fallback)) && theme != QLatin1String(fallback)) {
                QIcon::setFallbackThemeName(QLatin1String(fallback));
                break;
            }
        }
    }
}

void setupApplication(const QString& version) {
    QGuiApplication::setApplicationName("atlas");
    QGuiApplication::setApplicationDisplayName("Atlas");
    QGuiApplication::setOrganizationName("astra-atlas");
    QGuiApplication::setApplicationVersion(version);

    adoptPreviousSettings();

    QFontDatabase::addApplicationFont(":/qt/qml/atlas/assets/fonts/GoogleSansFlex.ttf");
    QFontDatabase::addApplicationFont(":/qt/qml/atlas/assets/fonts/MaterialSymbolsRounded.ttf");
    QGuiApplication::setWindowIcon(QIcon(":/qt/qml/atlas/assets/atlas.svg"));
    ensureIconTheme();
    // Initialise the icon theme engine on the main thread.
    (void)QIcon::fromTheme("folder");
}

// ---- Key sequences ----

QString normalizeKeySequence(const QString& sequence) {
    if (sequence.trimmed().isEmpty())
        return {};
    const QKeySequence ks(sequence);
    if (ks.isEmpty())
        return {};
    return ks.toString(QKeySequence::PortableText);
}

QString keySequenceFromKey(int key, int modifiers) {
    const auto k = static_cast<Qt::Key>(key);
    switch (k) {
    case Qt::Key_unknown:
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_Meta:
    case Qt::Key_AltGr:
        return {};
    default:
        break;
    }
    const auto mods = static_cast<Qt::KeyboardModifiers>(modifiers) & Qt::KeyboardModifierMask;
    return QKeySequence(QKeyCombination(mods, k)).toString(QKeySequence::PortableText);
}

bool isBareKeySequence(const QString& sequence) {
    const QKeySequence ks(sequence);
    if (ks.isEmpty())
        return false;
    const QKeyCombination combo = ks[0];
    if (combo.keyboardModifiers() != Qt::NoModifier)
        return false;
    const int key = static_cast<int>(combo.key());
    // Function/navigation/special keys live at or above Qt::Key_Escape
    // (0x01000000) and must never count as bare printable keys.
    if (key < 0x20 || key > 0xFFFF)
        return false;
    if (key >= 0xD800 && key <= 0xDFFF)
        return false;
    const QChar ch(key);
    return ch.isPrint() && !ch.isSpace();
}

// ---- Misc ----

QString formatDateTime(std::int64_t msecs, int format, const QString& pattern) {
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(msecs);
    switch (format) {
    case 0:
        return QLocale::system().toString(dt, QLocale::ShortFormat);
    case 2:
        return QLocale::system().toString(dt, QLocale::LongFormat);
    case 3: {
        const QString rendered = QLocale::system().toString(dt, pattern);
        return rendered.isEmpty() ? dt.toString(QStringLiteral("yyyy-MM-dd hh:mm")) : rendered;
    }
    default:
        return dt.toString(QStringLiteral("yyyy-MM-dd hh:mm"));
    }
}

int queryKeyboardModifiers() {
    return static_cast<int>(QGuiApplication::queryKeyboardModifiers());
}

QSize imageSize(const QString& path) {
    QImageReader reader(path);
    return reader.size();
}

// ---- Clipboard ----

void clipboardWatch(std::function<void()> onChange) {
    QObject::connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, qApp, std::move(onChange));
}

void clipboardSetFiles(const QStringList& paths, bool cut) {
    QList<QUrl> urls;
    urls.reserve(paths.size());
    for (const QString& path : paths)
        urls.append(paths::toUrl(path));

    // Written the way Dolphin writes it: KDE URLs plus the cut flag.
    auto* mimeData = new QMimeData();
    KUrlMimeData::setUrls(urls, urls, mimeData);
    KIO::setClipboardDataCut(mimeData, cut);
    QGuiApplication::clipboard()->setMimeData(mimeData);
}

void clipboardSetText(const QString& text) {
    QGuiApplication::clipboard()->setText(text);
}

ClipboardState clipboardRead() {
    ClipboardState state;
    state.cut = false;
    const QMimeData* mimeData = QGuiApplication::clipboard()->mimeData();
    if (!mimeData)
        return state;

    // KUrlMimeData also understands KDE's own URL formats and portal
    // transfers from sandboxed apps.
    const QList<QUrl> urls = KUrlMimeData::urlsFromMimeData(mimeData);
    if (!urls.isEmpty()) {
        state.cut = KIO::isClipboardDataCut(mimeData);
        for (const QUrl& url : urls)
            state.files.append(paths::fromUrl(url));
    }

    // Image data (screenshots, copied images, ...), re-encoded as PNG.
    QImage image;
    if (mimeData->hasImage())
        image = qvariant_cast<QImage>(mimeData->imageData());
    if (image.isNull()) {
        static const char* kImageFormats[] = { "image/png", "image/jpeg", "image/bmp", "image/gif", "image/webp" };
        for (const char* fmt : kImageFormats) {
            if (mimeData->hasFormat(fmt)) {
                image = QImage::fromData(mimeData->data(fmt));
                if (!image.isNull())
                    break;
            }
        }
    }
    if (!image.isNull()) {
        QByteArray pngData;
        QBuffer buffer(&pngData);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "PNG");
        state.imagePngBase64 = QString::fromLatin1(pngData.toBase64());
    }
    return state;
}

// ---- Native drag ----

static const QMimeDatabase& mimeDb() {
    static const QMimeDatabase db;
    return db;
}

static QString dragIconName(const QFileInfo& fi) {
    if (fi.isDir()) {
        static const QStringList specialDirs = { "Desktop", "Documents", "Downloads", "Music", "Pictures", "Public", "Templates", "Videos" };
        if (specialDirs.contains(fi.fileName())) {
            const QString name = QString("folder-%1").arg(fi.fileName().toLower());
            if (QIcon::hasThemeIcon(name))
                return name;
        }
        return QStringLiteral("inode-directory");
    }
    const QMimeType mime = mimeDb().mimeTypeForFile(fi);
    QString mimeIcon = mime.name();
    mimeIcon.replace('/', '-');
    if (QIcon::hasThemeIcon(mimeIcon))
        return mimeIcon;
    if (QIcon::hasThemeIcon(mime.iconName()))
        return mime.iconName();
    if (QIcon::hasThemeIcon(mime.genericIconName()))
        return mime.genericIconName();
    return QStringLiteral("text-plain");
}

// A card like the grid view's: icon or thumbnail, elided name, and a "+N"
// badge when several items are dragged. Colours are the default dark palette.
static QPixmap renderDragCard(const QStringList& paths, int cardW, int cardH, int iSize) {
    QPixmap pixmap(cardW, cardH);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setRenderHint(QPainter::TextAntialiasing);

    const QColor cardBg("#5a3f48");
    const QColor onCard("#ffd9e3");
    const QColor primary("#ffb0ca");
    const QColor onPrimary("#541d34");

    painter.setBrush(cardBg);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(0, 0, cardW, cardH, 16, 16);

    const QFileInfo firstFi(paths.first());
    QPixmap iconPix;
    const QString suffix = firstFi.suffix().toLower();
    if (suffix == "png" || suffix == "jpg" || suffix == "jpeg" || suffix == "webp" || suffix == "svg") {
        const QImage img(firstFi.filePath());
        if (!img.isNull())
            iconPix = QPixmap::fromImage(img.scaled(iSize, iSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    if (iconPix.isNull()) {
        QIcon icon = QIcon::fromTheme(dragIconName(firstFi));
        if (icon.isNull())
            icon = QIcon::fromTheme("folder");
        if (icon.isNull())
            icon = QIcon::fromTheme("text-plain");
        iconPix = icon.pixmap(iSize, iSize);
    }

    const int iconY = 8;
    painter.drawPixmap((cardW - iconPix.width()) / 2, iconY, iconPix);

    painter.setPen(onCard);
    QFont font = qApp->font();
    font.setPixelSize(12);
    font.setWeight(QFont::Normal);
    painter.setFont(font);
    QString label = firstFi.fileName();
    if (label.isEmpty())
        label = firstFi.filePath();
    const QRect textRect(8, iconY + iSize + 6, cardW - 16, cardH - (iconY + iSize + 6) - 4);
    painter.drawText(textRect, Qt::AlignHCenter | Qt::AlignTop, painter.fontMetrics().elidedText(label, Qt::ElideMiddle, cardW - 16));

    if (paths.size() > 1) {
        const QRect badgeRect(cardW - 26 - 6, 6, 26, 20);
        painter.setBrush(primary);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(badgeRect, 10, 10);
        painter.setPen(onPrimary);
        QFont badgeFont = painter.font();
        badgeFont.setPointSize(8);
        badgeFont.setBold(true);
        painter.setFont(badgeFont);
        painter.drawText(badgeRect, Qt::AlignCenter, QString("+%1").arg(paths.size() - 1));
    }
    painter.end();
    return pixmap;
}

void startNativeDrag(const QStringList& paths, int cardWidth, int cardHeight, int iconSize, std::function<void()> onFinished) {
    if (paths.isEmpty()) {
        onFinished();
        return;
    }

    QList<QUrl> urls;
    for (const QString& path : paths)
        urls.append(paths::toUrl(path));
    auto* mimeData = new QMimeData();
    KUrlMimeData::setUrls(urls, urls, mimeData);
    mimeData->setText(paths.join("\n"));

    const int cardW = cardWidth > 0 ? cardWidth : 140;
    const int cardH = cardHeight > 0 ? cardHeight : 110;
    const int iSize = iconSize > 0 ? iconSize : 48;

    auto* drag = new QDrag(qApp);
    drag->setMimeData(mimeData);
    drag->setPixmap(renderDragCard(paths, cardW, cardH, iSize));
    drag->setHotSpot(QPoint(cardW / 2, cardH / 2));

    // Defer exec() out of the caller's QML signal handler: exec() runs a
    // nested event loop, and if the dragged item gets destroyed mid-drag
    // (e.g. switching tabs via hover-to-open resets the view), returning
    // into the destroyed handler frame would abort.
    QPointer<QDrag> dragGuard(drag);
    QTimer::singleShot(0, qApp, [dragGuard, onFinished = std::move(onFinished)]() {
        if (dragGuard)
            dragGuard->exec(Qt::CopyAction | Qt::MoveAction, Qt::CopyAction);
        if (dragGuard)
            dragGuard->deleteLater();
        onFinished();
    });
}

} // namespace atlas::native
