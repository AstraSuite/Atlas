#include "papiruswatcher.hpp"

#include "app/appcontroller.hpp"
#include "util/paths.hpp"
#include "util/process.hpp"
#include "util/settings.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>

namespace atlas {

namespace {

const QStringList kColors = { QStringLiteral("adwaita"), QStringLiteral("black"), QStringLiteral("blue"), QStringLiteral("bluegrey"),
    QStringLiteral("breeze"), QStringLiteral("brown"), QStringLiteral("carmine"), QStringLiteral("cyan"), QStringLiteral("darkcyan"),
    QStringLiteral("deeporange"), QStringLiteral("green"), QStringLiteral("grey"), QStringLiteral("indigo"), QStringLiteral("magenta"),
    QStringLiteral("nordic"), QStringLiteral("orange"), QStringLiteral("palebrown"), QStringLiteral("paleorange"), QStringLiteral("pink"),
    QStringLiteral("red"), QStringLiteral("teal"), QStringLiteral("violet"), QStringLiteral("white"), QStringLiteral("yaru"),
    QStringLiteral("yellow") };

const QStringList kPlacesSizes = { QStringLiteral("16x16"), QStringLiteral("22x22"), QStringLiteral("24x24"), QStringLiteral("32x32"),
    QStringLiteral("48x48"), QStringLiteral("64x64"), QStringLiteral("scalable"), QStringLiteral("symbolic") };

QString configHome() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
}

QStringList iconBaseDirs() {
    const QString home = paths::home();
    QStringList dirs = QIcon::themeSearchPaths();
    dirs << home + QStringLiteral("/.icons") << home + QStringLiteral("/.local/share/icons") << QStringLiteral("/usr/local/share/icons")
         << QStringLiteral("/usr/share/icons");
    return dirs;
}

QString readKeepFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};
    QTextStream in(&file);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.startsWith(QLatin1String("color=")))
            return line.mid(6).trimmed();
        if (line.startsWith(QLatin1String("folder_color=")))
            return line.mid(13).trimmed();
    }
    return {};
}

// The colour papirus-folders linked 48x48/places/folder.svg to.
QString detectColorFromSymlink() {
    static const QRegularExpression re(QStringLiteral("folder-([a-zA-Z0-9_-]+)\\.svg"));
    for (const QString& base : iconBaseDirs()) {
        const QString target = QFile::symLinkTarget(base + QStringLiteral("/Papirus/48x48/places/folder.svg"));
        if (target.isEmpty())
            continue;
        const auto m = re.match(target);
        if (m.hasMatch())
            return m.captured(1);
    }
    return {};
}

QString detectCurrentColor() {
    for (const QString& keep : { configHome() + QStringLiteral("/papirus-folders/keep"), QStringLiteral("/var/lib/papirus-folders/keep"),
             QStringLiteral("/etc/papirus-folders/keep") }) {
        const QString color = readKeepFile(keep);
        if (!color.isEmpty())
            return color;
    }
    const QString color = detectColorFromSymlink();
    return color.isEmpty() ? QStringLiteral("default") : color;
}

} // namespace

PapirusWatcher::PapirusWatcher() {
    // Coalesce change bursts: act 600ms after the last one.
    m_debounce.setSingleShot(true);
    m_debounce.setInterval(600);
    connect(&m_debounce, &QTimer::timeout, this, &PapirusWatcher::onDebounceTimeout);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_debounce, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_debounce, qOverload<>(&QTimer::start));
    m_enabled = settings::value(QStringLiteral("icons/papirusFolders"), true).toBool();
    updateState();
}

void PapirusWatcher::updateState() {
    const bool active = m_enabled && isThemeActive() && isAvailable();
    if (active) {
        scanAndWatch();
        m_lastColor = detectCurrentColor();
        m_lastSymlinkTarget = detectColorFromSymlink();
    } else {
        m_debounce.stop();
        if (!m_watcher.files().isEmpty())
            m_watcher.removePaths(m_watcher.files());
        if (!m_watcher.directories().isEmpty())
            m_watcher.removePaths(m_watcher.directories());
    }
    if (active != m_active) {
        m_active = active;
        if (active)
            Q_EMIT colorChanged(m_lastColor);
    }
    Q_EMIT stateChanged();
}

void PapirusWatcher::setEnabled(bool enabled) {
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    settings::set(QStringLiteral("icons/papirusFolders"), enabled);
    updateState();
}

bool PapirusWatcher::isThemeActive() const {
    return QIcon::themeName().contains(QLatin1String("papirus"), Qt::CaseInsensitive);
}

bool PapirusWatcher::setColor(const QString& color) {
    if (!m_active)
        return false;
    const QString exe = process::find(QStringLiteral("papirus-folders"));
    if (exe.isEmpty())
        return false;
    const bool ok = process::run(exe, { QStringLiteral("-C"), color }, 5000).ok();
    reload();
    return ok;
}

QString PapirusWatcher::currentColor() const {
    return m_active ? detectCurrentColor() : QString();
}

QStringList PapirusWatcher::availableColors() const {
    return kColors;
}

bool PapirusWatcher::isAvailable() const {
    if (QStandardPaths::findExecutable(QStringLiteral("papirus-folders")).isEmpty())
        return false;
    for (const QString& base : iconBaseDirs()) {
        if (QFileInfo::exists(base + QStringLiteral("/Papirus/index.theme")))
            return true;
    }
    return false;
}

void PapirusWatcher::addPath(const QString& path, bool isDir) {
    const QFileInfo info(path);
    const bool ok = isDir ? info.isDir() : info.isFile();
    if (ok && !m_watcher.files().contains(path) && !m_watcher.directories().contains(path))
        m_watcher.addPath(path);
}

void PapirusWatcher::scanAndWatch() {
    for (const QString& dir : { configHome() + QStringLiteral("/papirus-folders"), QStringLiteral("/var/lib/papirus-folders"),
             QStringLiteral("/etc/papirus-folders") }) {
        addPath(dir, true);
        addPath(dir + QStringLiteral("/keep"), false);
    }

    QStringList bases = iconBaseDirs();
    for (const QString& d : qEnvironmentVariable("XDG_DATA_DIRS").split(QLatin1Char(':'), Qt::SkipEmptyParts))
        bases.append(d + QStringLiteral("/icons"));
    bases.removeDuplicates();
    for (const QString& base : std::as_const(bases)) {
        const QFileInfoList themes = QDir(base).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QFileInfo& theme : themes) {
            if (!theme.fileName().toLower().contains(QLatin1String("papirus")))
                continue;
            const QString themePath = theme.absoluteFilePath();
            addPath(themePath, true);
            addPath(themePath + QStringLiteral("/icon-theme.cache"), false);
            addPath(themePath + QStringLiteral("/index.theme"), false);
            // papirus-folders changes the symlinks in the places folders.
            for (const QString& size : kPlacesSizes)
                addPath(themePath + QLatin1Char('/') + size + QStringLiteral("/places"), true);
        }
    }
}

void PapirusWatcher::onDebounceTimeout() {
    if (!m_active)
        return;
    // Watch again anything that was replaced or recreated.
    scanAndWatch();
    const QString color = detectCurrentColor();
    const QString symlink = detectColorFromSymlink();
    if (color == m_lastColor && symlink == m_lastSymlinkTarget && !m_lastColor.isEmpty())
        return;
    m_lastColor = color;
    m_lastSymlinkTarget = symlink;
    notify(color);
}

void PapirusWatcher::notify(const QString& color) {
    AppController::instance()->triggerIconReload();
    Q_EMIT colorChanged(color);
    Q_EMIT themeReloaded();
}

void PapirusWatcher::reload() {
    // The icon theme may have changed since; only reload icons then.
    updateState();
    if (!m_active) {
        AppController::instance()->triggerIconReload();
        Q_EMIT themeReloaded();
        return;
    }
    scanAndWatch();
    m_lastColor = detectCurrentColor();
    m_lastSymlinkTarget = detectColorFromSymlink();
    notify(m_lastColor);
}

} // namespace atlas
