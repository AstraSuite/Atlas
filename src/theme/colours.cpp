#include "colours.hpp"

#include "app/cli.hpp"
#include "nerd.hpp"
#include "theme/tokens.hpp"
#include "util/paths.hpp"
#include "util/settings.hpp"

#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace atlas {

namespace {

constexpr std::array<const char*, M3Palette::kCount> kNames = { "m3background", "m3onBackground", "m3surface", "m3surfaceDim", "m3surfaceBright", "m3surfaceContainerLowest", "m3surfaceContainerLow", "m3surfaceContainer", "m3surfaceContainerHigh", "m3surfaceContainerHighest", "m3onSurface", "m3surfaceVariant", "m3onSurfaceVariant", "m3inverseSurface", "m3inverseOnSurface", "m3outline", "m3outlineVariant", "m3shadow", "m3scrim", "m3surfaceTint", "m3primary", "m3onPrimary", "m3primaryContainer", "m3onPrimaryContainer", "m3secondary", "m3onSecondary", "m3secondaryContainer", "m3onSecondaryContainer", "m3tertiary", "m3onTertiary", "m3tertiaryContainer", "m3onTertiaryContainer", "m3error", "m3onError", "m3errorContainer", "m3onErrorContainer" };
constexpr std::array<const char*, M3Palette::kCount> kDark = { "#191114", "#efdfe2", "#191114", "#191114", "#403739", "#130c0e", "#22191c", "#261d20", "#31282a", "#3c3235", "#efdfe2", "#514347", "#d5c2c6", "#efdfe2", "#372e30", "#9e8c91", "#514347", "#000000", "#000000", "#ffb0ca", "#ffb0ca", "#541d34", "#6f334a", "#ffd9e3", "#e2bdc7", "#422932", "#5a3f48", "#ffd9e3", "#f0bc95", "#48290c", "#b58763", "#000000", "#ffb4ab", "#690005", "#93000a", "#ffdad6" };
constexpr std::array<const char*, M3Palette::kCount> kLight = { "#fff8f8", "#22191c", "#fff8f8", "#e6dadc", "#fff8f8", "#ffffff", "#fcf1f3", "#f7ebed", "#f1e5e8", "#ebdfe2", "#22191c", "#f2dde2", "#514347", "#372e30", "#faeeef", "#837377", "#d5c2c6", "#000000", "#000000", "#8b4a62", "#8b4a62", "#ffffff", "#ffd9e3", "#39071f", "#745660", "#ffffff", "#ffd9e3", "#2b151d", "#7e5635", "#ffffff", "#ffdcc3", "#2f1500", "#ba1a1a", "#ffffff", "#ffdad6", "#410002" };

// preferences/uiStyle: follow KiiteShell's look, or pick one.
constexpr int kStyleFollowKiite = 0;
constexpr int kStyleTty = 2;

int indexOf(const char* name) {
    for (int i = 0; i < M3Palette::kCount; ++i) {
        if (qstrcmp(kNames[i], name) == 0)
            return i;
    }
    return -1;
}

// TTY's neutrals, from KiiteShell's look::ink: tinted toward its default
// accent like a terminal scheme.
namespace ink {
const QColor ground(0x0b, 0x0e, 0x0d);
const QColor raised(0x0f, 0x13, 0x12);
const QColor row(0x16, 0x21, 0x1f);
const QColor tab(0x1f, 0x2a, 0x28);
const QColor border(0x2f, 0x3a, 0x37);
const QColor text(0xcf, 0xd8, 0xd5);
const QColor bright(0xe7, 0xee, 0xec);
const QColor variant(0x9a, 0xa6, 0xa2);
const QColor dim(0x7d, 0x8a, 0x86);
const QColor error(0xe5, 0x83, 0x8a);
const QColor black(0, 0, 0);
} // namespace ink

// c laid over the TTY ground at alpha.
QColor tint(const QColor& c, double alpha) {
    const auto mix = [alpha](int g, int v) { return qRound(g + (v - g) * alpha); };
    return QColor(mix(ink::ground.red(), c.red()), mix(ink::ground.green(), c.green()), mix(ink::ground.blue(), c.blue()));
}

// The scheme's palette as TTY shows it: its accents stay, its surfaces
// flatten to one ground that borders, not tones, divide (KiiteShell's
// tty_palette).
QColor ttyColor(const QString& name, const std::array<QColor, M3Palette::kCount>& base) {
    const auto get = [&base](const char* n) { return base[indexOf(n)]; };
    const QColor primary = get("m3primary");
    const QColor tertiary = get("m3tertiary");
    static const QHash<QString, int> kinds = {
        { QStringLiteral("m3primary"), 1 }, { QStringLiteral("m3surfaceTint"), 1 }, { QStringLiteral("m3onPrimaryContainer"), 1 },
        { QStringLiteral("m3onSecondaryContainer"), 1 }, { QStringLiteral("m3secondary"), 2 }, { QStringLiteral("m3tertiary"), 3 },
        { QStringLiteral("m3onTertiaryContainer"), 3 }, { QStringLiteral("m3onPrimary"), 4 }, { QStringLiteral("m3onSecondary"), 4 },
        { QStringLiteral("m3onTertiary"), 4 }, { QStringLiteral("m3onError"), 4 }, { QStringLiteral("m3primaryContainer"), 5 },
        { QStringLiteral("m3secondaryContainer"), 6 }, { QStringLiteral("m3surfaceBright"), 6 }, { QStringLiteral("m3tertiaryContainer"), 7 },
        { QStringLiteral("m3error"), 8 }, { QStringLiteral("m3onErrorContainer"), 8 }, { QStringLiteral("m3errorContainer"), 9 },
        { QStringLiteral("m3onBackground"), 10 }, { QStringLiteral("m3onSurface"), 10 }, { QStringLiteral("m3surfaceVariant"), 11 },
        { QStringLiteral("m3surfaceContainerHighest"), 11 }, { QStringLiteral("m3onSurfaceVariant"), 12 }, { QStringLiteral("m3outline"), 13 },
        { QStringLiteral("m3outlineVariant"), 14 }, { QStringLiteral("m3surfaceContainerHigh"), 15 }, { QStringLiteral("m3inverseSurface"), 15 },
        { QStringLiteral("m3inverseOnSurface"), 16 }, { QStringLiteral("m3shadow"), 17 }, { QStringLiteral("m3scrim"), 17 },
    };
    switch (kinds.value(name, 0)) {
    case 1: return primary;
    case 2: return get("m3secondary");
    case 3: return tertiary;
    case 4: return ink::ground;
    case 5: return tint(primary, 0.18);
    case 6: return ink::tab;
    case 7: return tint(tertiary, 0.18);
    case 8: return ink::error;
    case 9: return tint(ink::error, 0.2);
    case 10: return ink::text;
    case 11: return ink::row;
    case 12: return ink::variant;
    case 13: return ink::dim;
    case 14: return ink::border;
    case 15: return ink::raised;
    case 16: return ink::bright;
    case 17: return ink::black;
    default: return ink::ground;
    }
}

// "surface_container_high" -> "m3surfaceContainerHigh"
QString kiiteKeyToName(const QString& key) {
    QString out = QStringLiteral("m3");
    bool upper = false;
    for (const QChar c : key) {
        if (c == QLatin1Char('_')) {
            upper = true;
        } else if (upper) {
            out += c.toUpper();
            upper = false;
        } else {
            out += c;
        }
    }
    return out;
}

QString stateHome() {
    const QString env = qEnvironmentVariable("XDG_STATE_HOME");
    return env.startsWith(QLatin1Char('/')) ? env : paths::home() + QStringLiteral("/.local/state");
}

QString kiiteColorsFile() {
    return stateHome() + QStringLiteral("/kiite/user/generated/colors.json");
}

QString caelestiaSchemeFile() {
    return stateHome() + QStringLiteral("/caelestia/scheme.json");
}

QString kiiteConfigFile() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/kiite/config.json");
}

QJsonObject readJsonObject(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(file.readAll()).object();
}

// KiiteShell's appearance: whether its theme is "tty", and its monospace and
// Nerd icon faces.
struct KiiteAppearance {
    bool present = false;
    bool tty = false;
    QString mono;
    QString iconNerd;
};

KiiteAppearance kiiteAppearance() {
    const QJsonObject root = readJsonObject(kiiteConfigFile());
    if (!root.contains(QStringLiteral("appearance")))
        return {};
    const QJsonObject appearance = root.value(QStringLiteral("appearance")).toObject();
    const QJsonObject fonts = appearance.value(QStringLiteral("fonts")).toObject();
    return {
        true,
        appearance.value(QStringLiteral("theme")).toString().compare(QLatin1String("tty"), Qt::CaseInsensitive) == 0,
        fonts.value(QStringLiteral("monospace")).toString(),
        fonts.value(QStringLiteral("iconNerd")).toString(),
    };
}

struct Scheme {
    bool valid = false;
    bool light = false;
    QHash<QString, QColor> colours;
};

// KiiteShell's generated palette: snake_case roles, no mode, so the mode is
// read off the background.
Scheme readKiiteScheme() {
    const QJsonObject map = readJsonObject(kiiteColorsFile());
    Scheme scheme;
    for (auto it = map.begin(); it != map.end(); ++it) {
        const QColor c(it.value().toString());
        if (c.isValid())
            scheme.colours.insert(kiiteKeyToName(it.key()), c);
    }
    const QColor bg = scheme.colours.value(QStringLiteral("m3background"));
    if (!bg.isValid())
        return {};
    const double luma = 0.2126 * bg.red() + 0.7152 * bg.green() + 0.0722 * bg.blue();
    scheme.valid = true;
    scheme.light = luma > 127.0;
    return scheme;
}

// Caelestia's scheme: mode and colours of camelCase roles without "#".
Scheme readCaelestiaScheme() {
    const QJsonObject root = readJsonObject(caelestiaSchemeFile());
    if (root.isEmpty())
        return {};
    Scheme scheme;
    scheme.valid = true;
    scheme.light = root.value(QStringLiteral("mode")).toString() == QLatin1String("light");
    const QJsonObject colours = root.value(QStringLiteral("colours")).toObject();
    for (auto it = colours.begin(); it != colours.end(); ++it) {
        const QColor c(QLatin1Char('#') + it.value().toString());
        if (c.isValid())
            scheme.colours.insert(QStringLiteral("m3") + it.key(), c);
    }
    return scheme;
}

} // namespace

// ---- M3Palette ----

const std::array<const char*, M3Palette::kCount>& M3Palette::names() {
    return kNames;
}

M3Palette::M3Palette(QObject* parent)
    : QObject(parent) {
    loadDefaults(false);
}

QColor M3Palette::color(int index) const {
    return m_tty ? ttyColor(QLatin1String(kNames[index]), m_colors) : m_colors[index];
}

void M3Palette::loadDefaults(bool light) {
    const auto& source = light ? kLight : kDark;
    for (int i = 0; i < kCount; ++i)
        m_colors[i] = QColor(QLatin1String(source[i]));
    Q_EMIT paletteChanged();
}

void M3Palette::apply(const QHash<QString, QColor>& colours) {
    for (auto it = colours.begin(); it != colours.end(); ++it) {
        const int i = indexOf(it.key().toLatin1().constData());
        if (i >= 0)
            m_colors[i] = it.value();
    }
    Q_EMIT paletteChanged();
}

void M3Palette::setTty(bool tty) {
    if (m_tty == tty)
        return;
    m_tty = tty;
    Q_EMIT paletteChanged();
}

// ---- Colours ----

Colours::Colours()
    : m_style(qBound(0, settings::value(QStringLiteral("preferences/uiStyle"), kStyleFollowKiite).toInt(), 2))
    , m_palette(new M3Palette(this))
    , m_tPalette(new M3Palette(this)) {
    reload();
    applyStyle();

    // A forced --light/--dark lasts until the scheme next changes.
    if (cli::options().forceLight)
        setLight(*cli::options().forceLight);

    // Let a writer finish flushing before reading.
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(20);
    connect(&m_reloadTimer, &QTimer::timeout, this, [this] {
        watchFiles();
        reload();
        applyStyle();
    });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reloadTimer, qOverload<>(&QTimer::start));
    watchFiles();
}

// Watches each file and its folder: the files are often replaced rather than
// edited, which ends a watch on the file itself.
void Colours::watchFiles() {
    const QStringList watching = m_watcher.files() + m_watcher.directories();
    for (const QString& file : { kiiteColorsFile(), caelestiaSchemeFile(), kiiteConfigFile() }) {
        const QString dir = QFileInfo(file).absolutePath();
        if (QFileInfo(dir).isDir() && !watching.contains(dir))
            m_watcher.addPath(dir);
        if (QFileInfo::exists(file) && !watching.contains(file))
            m_watcher.addPath(file);
    }
}

bool Colours::kiiteAvailable() const {
    return QFileInfo::exists(kiiteConfigFile());
}

QString Colours::nerdGlyph(const QString& name) const {
    if (m_nerdFamily.isEmpty())
        return {};
    return nerd::glyph(name);
}

void Colours::setLight(bool light) {
    if (m_light == light)
        return;
    m_light = light;
    m_palette->loadDefaults(light);
    m_tPalette->loadDefaults(light);
    Q_EMIT lightChanged();
}

void Colours::setStyle(int style) {
    style = qBound(0, style, 2);
    if (m_style == style)
        return;
    m_style = style;
    settings::set(QStringLiteral("preferences/uiStyle"), style);
    Q_EMIT styleChanged();
    applyStyle();
}

// Works out whether TTY is on (--tty, the style preference, or KiiteShell's
// own theme) and switches the palettes and tokens over.
void Colours::applyStyle() {
    const KiiteAppearance kiite = kiiteAppearance();
    const bool tty = cli::options().forceTty || (m_style == kStyleFollowKiite ? kiite.tty : m_style == kStyleTty);
    if (m_tty == tty)
        return;
    config::TokensSingleton::instance()->setTty(tty, kiite.mono);
    m_nerdFamily = tty ? nerd::pickFace(QFontDatabase::families(), { kiite.iconNerd, kiite.mono }) : QString();
    m_tty = tty;
    m_palette->setTty(tty);
    m_tPalette->setTty(tty);
    Q_EMIT ttyChanged();
    Q_EMIT lightChanged();
}

// Loads KiiteShell's scheme, else Caelestia's.
void Colours::reload() {
    Scheme scheme = readKiiteScheme();
    if (!scheme.valid)
        scheme = readCaelestiaScheme();
    if (!scheme.valid)
        return;
    if (m_light != scheme.light) {
        m_light = scheme.light;
        Q_EMIT lightChanged();
    }
    m_palette->apply(scheme.colours);
    m_tPalette->apply(scheme.colours);
    QList<QColor> terminal;
    for (int i = 0; i < 16; ++i) {
        const QColor c = scheme.colours.value(QStringLiteral("m3term%1").arg(i));
        if (!c.isValid())
            break;
        terminal.append(c);
    }
    m_terminal = terminal.size() == 16 ? terminal : QList<QColor>();
}

} // namespace atlas
