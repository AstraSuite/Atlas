#pragma once

// Colours: the Material 3 palette, following KiiteShell's generated scheme
// (~/.local/state/kiite/user/generated/colors.json), else Caelestia's
// (~/.local/state/caelestia/scheme.json), else a built-in one; and the look,
// Material 3 or TTY, the latter as KiiteShell draws it. Both schemes are
// optional reads: Atlas needs neither installed.

#include "util/singleton.hpp"

#include <QColor>
#include <QFileSystemWatcher>
#include <QList>
#include <QObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>
#include <array>

namespace atlas {

class M3Palette : public QObject {
    Q_OBJECT
    QML_ANONYMOUS

    Q_PROPERTY(QColor m3background READ m3background NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onBackground READ m3onBackground NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surface READ m3surface NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceDim READ m3surfaceDim NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceBright READ m3surfaceBright NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceContainerLowest READ m3surfaceContainerLowest NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceContainerLow READ m3surfaceContainerLow NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceContainer READ m3surfaceContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceContainerHigh READ m3surfaceContainerHigh NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceContainerHighest READ m3surfaceContainerHighest NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onSurface READ m3onSurface NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceVariant READ m3surfaceVariant NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onSurfaceVariant READ m3onSurfaceVariant NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3inverseSurface READ m3inverseSurface NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3inverseOnSurface READ m3inverseOnSurface NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3outline READ m3outline NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3outlineVariant READ m3outlineVariant NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3shadow READ m3shadow NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3scrim READ m3scrim NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3surfaceTint READ m3surfaceTint NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3primary READ m3primary NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onPrimary READ m3onPrimary NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3primaryContainer READ m3primaryContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onPrimaryContainer READ m3onPrimaryContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3secondary READ m3secondary NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onSecondary READ m3onSecondary NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3secondaryContainer READ m3secondaryContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onSecondaryContainer READ m3onSecondaryContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3tertiary READ m3tertiary NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onTertiary READ m3onTertiary NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3tertiaryContainer READ m3tertiaryContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onTertiaryContainer READ m3onTertiaryContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3error READ m3error NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onError READ m3onError NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3errorContainer READ m3errorContainer NOTIFY paletteChanged)
    Q_PROPERTY(QColor m3onErrorContainer READ m3onErrorContainer NOTIFY paletteChanged)

public:
    static constexpr int kCount = 36;
    static const std::array<const char*, kCount>& names();

    explicit M3Palette(QObject* parent = nullptr);

    [[nodiscard]] QColor m3background() const { return color(0); }
    [[nodiscard]] QColor m3onBackground() const { return color(1); }
    [[nodiscard]] QColor m3surface() const { return color(2); }
    [[nodiscard]] QColor m3surfaceDim() const { return color(3); }
    [[nodiscard]] QColor m3surfaceBright() const { return color(4); }
    [[nodiscard]] QColor m3surfaceContainerLowest() const { return color(5); }
    [[nodiscard]] QColor m3surfaceContainerLow() const { return color(6); }
    [[nodiscard]] QColor m3surfaceContainer() const { return color(7); }
    [[nodiscard]] QColor m3surfaceContainerHigh() const { return color(8); }
    [[nodiscard]] QColor m3surfaceContainerHighest() const { return color(9); }
    [[nodiscard]] QColor m3onSurface() const { return color(10); }
    [[nodiscard]] QColor m3surfaceVariant() const { return color(11); }
    [[nodiscard]] QColor m3onSurfaceVariant() const { return color(12); }
    [[nodiscard]] QColor m3inverseSurface() const { return color(13); }
    [[nodiscard]] QColor m3inverseOnSurface() const { return color(14); }
    [[nodiscard]] QColor m3outline() const { return color(15); }
    [[nodiscard]] QColor m3outlineVariant() const { return color(16); }
    [[nodiscard]] QColor m3shadow() const { return color(17); }
    [[nodiscard]] QColor m3scrim() const { return color(18); }
    [[nodiscard]] QColor m3surfaceTint() const { return color(19); }
    [[nodiscard]] QColor m3primary() const { return color(20); }
    [[nodiscard]] QColor m3onPrimary() const { return color(21); }
    [[nodiscard]] QColor m3primaryContainer() const { return color(22); }
    [[nodiscard]] QColor m3onPrimaryContainer() const { return color(23); }
    [[nodiscard]] QColor m3secondary() const { return color(24); }
    [[nodiscard]] QColor m3onSecondary() const { return color(25); }
    [[nodiscard]] QColor m3secondaryContainer() const { return color(26); }
    [[nodiscard]] QColor m3onSecondaryContainer() const { return color(27); }
    [[nodiscard]] QColor m3tertiary() const { return color(28); }
    [[nodiscard]] QColor m3onTertiary() const { return color(29); }
    [[nodiscard]] QColor m3tertiaryContainer() const { return color(30); }
    [[nodiscard]] QColor m3onTertiaryContainer() const { return color(31); }
    [[nodiscard]] QColor m3error() const { return color(32); }
    [[nodiscard]] QColor m3onError() const { return color(33); }
    [[nodiscard]] QColor m3errorContainer() const { return color(34); }
    [[nodiscard]] QColor m3onErrorContainer() const { return color(35); }

    void loadDefaults(bool light);
    void apply(const QHash<QString, QColor>& colours);
    void setTty(bool tty);

Q_SIGNALS:
    void paletteChanged();

private:
    [[nodiscard]] QColor color(int index) const;

    std::array<QColor, kCount> m_colors;
    bool m_tty = false;
};

class Colours : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(Colours)

    Q_PROPERTY(bool light READ isLight WRITE setLight NOTIFY lightChanged)
    Q_PROPERTY(atlas::M3Palette* palette READ palette CONSTANT)
    Q_PROPERTY(atlas::M3Palette* tPalette READ tPalette CONSTANT)
    Q_PROPERTY(int style READ style WRITE setStyle NOTIFY styleChanged)
    Q_PROPERTY(bool tty READ tty NOTIFY ttyChanged)
    Q_PROPERTY(bool kiiteAvailable READ kiiteAvailable CONSTANT)
    Q_PROPERTY(QString nerdFamily READ nerdFamily NOTIFY ttyChanged)

public:
    // TTY is dark only.
    [[nodiscard]] bool isLight() const { return m_light && !m_tty; }
    void setLight(bool light);
    [[nodiscard]] M3Palette* palette() const { return m_palette; }
    [[nodiscard]] M3Palette* tPalette() const { return m_tPalette; }
    [[nodiscard]] int style() const { return m_style; }
    void setStyle(int style);
    [[nodiscard]] bool tty() const { return m_tty; }
    [[nodiscard]] bool kiiteAvailable() const;
    [[nodiscard]] QString nerdFamily() const { return m_nerdFamily; }

    Q_INVOKABLE void reload();
    // The 16 terminal colours of the scheme (Caelestia's term0-term15), or
    // empty when it has none.
    [[nodiscard]] QList<QColor> terminalColours() const { return m_terminal; }
    // The Nerd glyph TTY draws for the Material symbol `name`; empty outside
    // TTY, without a Nerd face, or for a symbol it has none for.
    Q_INVOKABLE QString nerdGlyph(const QString& name) const;

Q_SIGNALS:
    void lightChanged();
    void styleChanged();
    void ttyChanged();

private:
    Colours();
    void watchFiles();
    void applyStyle();

    bool m_light = false;
    int m_style = 0;
    bool m_tty = false;
    QString m_nerdFamily;
    QList<QColor> m_terminal;
    M3Palette* m_palette;
    M3Palette* m_tPalette;
    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;
};

} // namespace atlas
