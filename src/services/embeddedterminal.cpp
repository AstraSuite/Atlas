#include "embeddedterminal.hpp"

#include "theme/colours.hpp"
#include "util/execline.hpp"
#include "util/qmlmodules.hpp"
#include "util/settings.hpp"

#include <KShell>

#include <QDir>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

namespace atlas {

namespace {

QString schemesDir() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation) + QStringLiteral("/astra-atlas/terminal-schemes");
}

QString rgb(const QColor& c) {
    return QStringLiteral("%1,%2,%3").arg(c.red()).arg(c.green()).arg(c.blue());
}

// The eight ANSI colours and their bright forms, from the palette when the
// scheme carries no terminal colours of its own.
QList<QColor> derivedColours(const M3Palette* p, bool light) {
    const auto mix = [](const QColor& a, const QColor& b, double t) {
        return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t, a.greenF() * (1 - t) + b.greenF() * t, a.blueF() * (1 - t) + b.blueF() * t);
    };
    // Hues the Material palette has no roles for, pulled toward its tone.
    const QColor green = light ? QColor(0x2e, 0x7d, 0x32) : QColor(0x8f, 0xd6, 0x94);
    const QColor yellow = light ? QColor(0x8d, 0x6e, 0x00) : QColor(0xe8, 0xc5, 0x6b);
    const QColor cyan = light ? QColor(0x00, 0x6a, 0x77) : QColor(0x7f, 0xd4, 0xe0);
    const QColor tone = p->m3primary();
    QList<QColor> normal {
        light ? p->m3inverseSurface() : p->m3surfaceContainerHighest(),
        p->m3error(),
        mix(green, tone, 0.2),
        mix(yellow, tone, 0.2),
        p->m3primary(),
        p->m3tertiary(),
        mix(cyan, tone, 0.2),
        p->m3onSurfaceVariant(),
    };
    QList<QColor> all = normal;
    for (const QColor& c : std::as_const(normal))
        all.append(light ? c.darker(120) : c.lighter(125));
    all[15] = p->m3onSurface();
    return all;
}

} // namespace

namespace {
const QString kShellKey = QStringLiteral("terminal/shellCommand");
}

EmbeddedTerminal::EmbeddedTerminal()
    : m_shellCommand(settings::value(kShellKey, QString()).toString()) {
}

void EmbeddedTerminal::setShellCommand(const QString& command) {
    const QString trimmed = command.trimmed();
    if (m_shellCommand == trimmed)
        return;
    m_shellCommand = trimmed;
    settings::set(kShellKey, trimmed);
    Q_EMIT shellCommandChanged();
}

QString EmbeddedTerminal::defaultShell() const {
    const QString shell = qEnvironmentVariable("SHELL");
    return shell.isEmpty() ? QStringLiteral("/bin/sh") : shell;
}

QStringList EmbeddedTerminal::shellProgram() const {
    if (m_shellCommand.isEmpty())
        return { defaultShell() };
    KShell::Errors error = KShell::NoError;
    const QStringList args = KShell::splitArgs(m_shellCommand, KShell::AbortOnMeta | KShell::TildeExpand, &error);
    if (error == KShell::NoError && !args.isEmpty())
        return args;
    return { QStringLiteral("/bin/sh"), QStringLiteral("-c"), m_shellCommand };
}

bool EmbeddedTerminal::followsFolders(const QString& program) const {
    static const QStringList shells { QStringLiteral("sh"), QStringLiteral("bash"), QStringLiteral("zsh"), QStringLiteral("fish"), QStringLiteral("dash"),
        QStringLiteral("ksh"), QStringLiteral("mksh"), QStringLiteral("yash"), QStringLiteral("ash") };
    return shells.contains(QFileInfo(program).fileName());
}

void EmbeddedTerminal::setupEnvironment() {
    // Respect a folder someone set on purpose.
    if (qEnvironmentVariableIsEmpty("COLORSCHEMES_DIR")) {
        QDir().mkpath(schemesDir());
        qputenv("COLORSCHEMES_DIR", QFile::encodeName(schemesDir()));
    }
}

bool EmbeddedTerminal::available() const {
    static const bool installed = qmlmodules::installed(this, QStringLiteral("QMLTermWidget"));
    return installed;
}

QString EmbeddedTerminal::prepareColorScheme(const QColor& background) const {
    const Colours* colours = Colours::instance();
    const M3Palette* p = colours->palette();
    QList<QColor> ansi = colours->terminalColours();
    if (ansi.size() != 16)
        ansi = derivedColours(p, colours->isLight());

    QString text;
    const auto section = [&text](const QString& name, const QColor& c) {
        text += QStringLiteral("[%1]\nColor=%2\n\n").arg(name, rgb(c));
    };
    const QColor bg(background.red(), background.green(), background.blue());
    section(QStringLiteral("Background"), bg);
    section(QStringLiteral("BackgroundIntense"), bg);
    section(QStringLiteral("Foreground"), p->m3onSurface());
    section(QStringLiteral("ForegroundIntense"), p->m3onSurface());
    for (int i = 0; i < 8; ++i) {
        section(QStringLiteral("Color%1").arg(i), ansi.at(i));
        section(QStringLiteral("Color%1Intense").arg(i), ansi.at(i + 8));
    }
    text += QStringLiteral("[General]\nDescription=Atlas\nOpacity=1\n");

    QDir().mkpath(schemesDir());
    QSaveFile file(schemesDir() + QStringLiteral("/atlas.colorscheme"));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(text.toUtf8());
        file.commit();
    }
    // The plugin points COLORSCHEMES_DIR at its own folder when it loads;
    // point it back here, since the plugin reads it only when the first
    // terminal is made.
    qputenv("COLORSCHEMES_DIR", QFile::encodeName(schemesDir()));
    return QStringLiteral("atlas");
}

QString EmbeddedTerminal::cdInput(const QString& path) const {
    // Ctrl+E then Ctrl+U: to the end of the line, then clear it, so a
    // half-typed command doesn't run with the cd on it.
    return QStringLiteral("\x05\x15 cd -- ") + execline::quote(path) + QLatin1Char('\r');
}

} // namespace atlas
