#include "networkmanager.hpp"

#include "models/placesmodel.hpp"
#include "promptservice.hpp"

#include <KIO/StatJob>
#include <KProtocolInfo>

namespace atlas {

namespace {

// Atlas's old GVFS scheme names, as KIO knows them.
QString kioScheme(const QString& scheme) {
    const QString s = scheme.toLower();
    if (s == QLatin1String("ssh"))
        return QStringLiteral("sftp");
    if (s == QLatin1String("dav") || s == QLatin1String("http"))
        return QStringLiteral("webdav");
    if (s == QLatin1String("davs") || s == QLatin1String("https"))
        return QStringLiteral("webdavs");
    return s;
}

} // namespace

QStringList NetworkManager::supportedSchemes() const {
    QStringList out;
    for (const char* s : { "sftp", "smb", "ftp", "ftps", "webdav", "webdavs", "nfs", "fish" }) {
        if (KProtocolInfo::isKnownProtocol(QLatin1String(s)))
            out.append(QLatin1String(s));
    }
    return out;
}

int NetworkManager::defaultPort(const QString& scheme) const {
    const QString s = kioScheme(scheme);
    if (s == QLatin1String("sftp") || s == QLatin1String("fish"))
        return 22;
    if (s == QLatin1String("ftp"))
        return 21;
    if (s == QLatin1String("ftps"))
        return 990;
    if (s == QLatin1String("smb"))
        return 445;
    if (s == QLatin1String("nfs"))
        return 2049;
    if (s == QLatin1String("webdav"))
        return 80;
    if (s == QLatin1String("webdavs"))
        return 443;
    return 0;
}

void NetworkManager::setConnecting(bool connecting) {
    if (m_isConnecting == connecting)
        return;
    m_isConnecting = connecting;
    Q_EMIT isConnectingChanged();
}

void NetworkManager::setError(const QString& error) {
    if (m_lastError == error)
        return;
    m_lastError = error;
    Q_EMIT lastErrorChanged();
}

void NetworkManager::connectSftp(const QString& host, int port, const QString& user, const QString& path, const QString& password, bool saveBookmark) {
    connectServer(QStringLiteral("sftp"), host, port, user, path, password, saveBookmark);
}

void NetworkManager::connectServer(const QString& scheme, const QString& host, int port, const QString& user, const QString& path,
    const QString& password, bool saveBookmark) {
    if (host.trimmed().isEmpty()) {
        setError(QStringLiteral("Enter a server address"));
        Q_EMIT connectionFinished(false, {}, m_lastError);
        return;
    }
    QUrl url;
    url.setScheme(kioScheme(scheme));
    url.setHost(host.trimmed());
    if (port > 0 && port != defaultPort(scheme))
        url.setPort(port);
    if (!user.trimmed().isEmpty())
        url.setUserName(user.trimmed());
    QString p = path.trimmed();
    if (!p.startsWith(QLatin1Char('/')))
        p.prepend(QLatin1Char('/'));
    url.setPath(p);
    connectUrl(url, password, saveBookmark);
}

void NetworkManager::connectUri(const QString& uri, const QString& password, bool saveBookmark) {
    QUrl url(uri.trimmed());
    if (!url.isValid() || url.scheme().isEmpty()) {
        setError(QStringLiteral("Not a valid address: %1").arg(uri));
        Q_EMIT connectionFinished(false, {}, m_lastError);
        return;
    }
    url.setScheme(kioScheme(url.scheme()));
    if (url.path().isEmpty())
        url.setPath(QStringLiteral("/"));
    connectUrl(url, password, saveBookmark);
}

void NetworkManager::connectUrl(QUrl url, const QString& password, bool saveBookmark) {
    if (!KProtocolInfo::isKnownProtocol(url)) {
        setError(QStringLiteral("%1:// is not supported (is kio-extras installed?)").arg(url.scheme()));
        Q_EMIT connectionFinished(false, {}, m_lastError);
        return;
    }
    // The password only rides along for this first stat; KIO's password
    // server keeps it for the session, and it never reaches the location.
    QUrl statUrl = url;
    if (!password.isEmpty())
        statUrl.setPassword(password);
    url.setPassword({});
    setError({});
    setConnecting(true);
    auto* job = KIO::stat(statUrl, KIO::StatJob::SourceSide, KIO::StatBasic, KIO::HideProgressInfo);
    // A first connection may ask to trust the host key: Atlas's prompt.
    attachPrompts(job);
    connect(job, &KJob::result, this, [this, job, url, saveBookmark] {
        setConnecting(false);
        if (job->error()) {
            setError(job->errorString());
            Q_EMIT connectionFinished(false, {}, m_lastError);
            return;
        }
        const QString location = url.toString();
        if (saveBookmark)
            PlacesModel::instance()->addBookmark(location, url.host(), url.scheme() == QLatin1String("smb") ? QStringLiteral("lan") : QStringLiteral("dns"));
        m_lastMountedPath = location;
        Q_EMIT lastMountedPathChanged();
        Q_EMIT connectionFinished(true, location, {});
    });
}

void NetworkManager::unmount(const QString& pathOrUri) {
    Q_EMIT unmounted(pathOrUri);
}

QString NetworkManager::findLocalMountPath(const QString& uri) const {
    return uri;
}

} // namespace atlas
