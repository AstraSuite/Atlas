#pragma once

// Watches papirus-folders' configuration and the Papirus theme folders, and
// reloads icons when the folder colour changes.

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
    Q_PROPERTY(bool isAvailable READ isAvailable CONSTANT)

public:
    [[nodiscard]] QString currentColor() const;
    [[nodiscard]] QStringList availableColors() const;
    [[nodiscard]] bool isAvailable() const;

    Q_INVOKABLE void reload();

Q_SIGNALS:
    void colorChanged(const QString& color);
    void themeReloaded();

private:
    PapirusWatcher();
    void addPath(const QString& path, bool isDir);
    void scanAndWatch();
    void onDebounceTimeout();
    void notify(const QString& color);

    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_lastColor;
    QString m_lastSymlinkTarget;
};

} // namespace atlas
