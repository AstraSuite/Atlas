#pragma once

// Path helpers. Locations are strings throughout Atlas: plain absolute paths
// for local files, URLs (trash:/, sftp://host/...) for everything KIO serves,
// and "recent:///" for the recent files view.

#include <QString>
#include <QUrl>

namespace atlas::paths {

QString home();
QString userDir(const QString& key, const QString& fallback); // XDG_*_DIR
QString templates();

QString cleanPath(const QString& path);
QString fileName(const QString& path);
QString parent(const QString& path);
bool isDir(const QString& path);
bool exists(const QString& path);

// True for "recent:" locations, which Atlas lists from recentlyused:/.
bool isRecent(const QString& location);
inline QString recentLocation() {
    return QStringLiteral("recent:///");
}

// True for anything that is not a plain local path.
bool isRemote(const QString& location);

// Location string <-> QUrl. Local paths become file URLs, "recent:" becomes
// recentlyused:/, anything else is parsed as a URL.
QUrl toUrl(const QString& location);
QString fromUrl(const QUrl& url);
// A path or file:// URL string from QML as a local path; other URLs unchanged.
QString fromString(const QString& pathOrUrl);

// Expands ~, ~user, $VAR and ${VAR}, resolves relative input against
// currentDir and cleans the result, keeping a trailing slash. URLs pass
// through untouched.
QString expandPath(const QString& input, const QString& currentDir = {});
QString shortenHome(const QString& path);

} // namespace atlas::paths
