#pragma once

// Recent files from the shared recently-used.xbel, read directly so the
// view works without Plasma Activities (which KIO's recentlyused:/ needs).

#include <QString>
#include <QStringList>

namespace atlas::recent {

// The xbel file, for watching.
QString storePath();
// Existing local files, most recently used first.
QStringList paths(int limit = 200);
void forget(const QString& path);

} // namespace atlas::recent
