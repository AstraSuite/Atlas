#pragma once

// NetworkManager: connects to servers as KIO locations (sftp://, smb://,
// ftp://, webdav://...). Nothing is mounted: the location is checked with a
// stat and then browsed directly, so no GVFS is needed.

#include "util/singleton.hpp"

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class NetworkManager : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(NetworkManager)

    Q_PROPERTY(bool isConnecting READ isConnecting NOTIFY isConnectingChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString lastMountedPath READ lastMountedPath NOTIFY lastMountedPathChanged)
    Q_PROPERTY(QStringList supportedSchemes READ supportedSchemes CONSTANT)

public:
    [[nodiscard]] bool isConnecting() const { return m_isConnecting; }
    [[nodiscard]] QString lastError() const { return m_lastError; }
    [[nodiscard]] QString lastMountedPath() const { return m_lastMountedPath; }
    [[nodiscard]] QStringList supportedSchemes() const;

    Q_INVOKABLE void connectSftp(const QString& host, int port, const QString& user, const QString& path, const QString& password, bool saveBookmark);
    Q_INVOKABLE void connectServer(const QString& scheme, const QString& host, int port, const QString& user, const QString& path,
        const QString& password, bool saveBookmark);
    Q_INVOKABLE int defaultPort(const QString& scheme) const;
    Q_INVOKABLE void connectUri(const QString& uri, const QString& password = {}, bool saveBookmark = false);
    // Nothing is mounted any more; kept so old callers still work.
    Q_INVOKABLE void unmount(const QString& pathOrUri);
    Q_INVOKABLE QString findLocalMountPath(const QString& uri) const;
    Q_INVOKABLE QStringList getActiveRemoteMounts() const { return {}; }

Q_SIGNALS:
    void isConnectingChanged();
    void lastErrorChanged();
    void lastMountedPathChanged();
    // localPath: the location to browse (a URL now).
    void connectionFinished(bool success, const QString& localPath, const QString& errorMessage);
    void unmounted(const QString& path);

private:
    NetworkManager() = default;
    void connectUrl(QUrl url, const QString& password, bool saveBookmark);
    void setConnecting(bool connecting);
    void setError(const QString& error);

    bool m_isConnecting = false;
    QString m_lastError;
    QString m_lastMountedPath;
};

} // namespace atlas
