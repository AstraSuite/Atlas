#pragma once

// Optional Papirus folder-colour integration. It is active only when the
// Papirus icon theme is the one in use, papirus-folders is installed, and the
// preference is on; otherwise Atlas just follows the current icon theme and
// this watches nothing. While active, it watches papirus-folders'
// configuration and the Papirus theme folders, and reloads icons when the
// folder colour changes.

#include "util/singleton.hpp"

#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class PapirusWatcher : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(PapirusWatcher)

    Q_PROPERTY(QString currentColor READ currentColor NOTIFY colorChanged)
    Q_PROPERTY(QStringList availableColors READ availableColors CONSTANT)
    // papirus-folders and a Papirus theme are both installed.
    Q_PROPERTY(bool isAvailable READ isAvailable NOTIFY stateChanged)
    // The icon theme in use is a Papirus variant.
    Q_PROPERTY(bool isThemeActive READ isThemeActive NOTIFY stateChanged)
    // The user preference (icons/papirusFolders, on by default).
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY stateChanged)
    // All three: the integration is running.
    Q_PROPERTY(bool active READ active NOTIFY stateChanged)

public:
    [[nodiscard]] QString currentColor() const;
    [[nodiscard]] QStringList availableColors() const;
    [[nodiscard]] bool isAvailable() const;
    [[nodiscard]] bool isThemeActive() const;
    [[nodiscard]] bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);
    [[nodiscard]] bool active() const { return m_active; }
    // Runs papirus-folders -C color; false when inactive or it fails.
    Q_INVOKABLE bool setColor(const QString& color);

    Q_INVOKABLE void reload();

Q_SIGNALS:
    void colorChanged(const QString& color);
    void themeReloaded();
    void stateChanged();

private:
    PapirusWatcher();
    void addPath(const QString& path, bool isDir);
    void scanAndWatch();
    void onDebounceTimeout();
    void notify(const QString& color);
    // Re-evaluates active; starts or stops watching to match.
    void updateState();

    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_lastColor;
    QString m_lastSymlinkTarget;
    bool m_enabled = true;
    bool m_active = false;
};

} // namespace atlas
