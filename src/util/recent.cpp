#include "recent.hpp"

#include <KRecentDocument>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
#include <QXmlStreamReader>
#include <algorithm>

namespace atlas::recent {

QString storePath() {
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/recently-used.xbel");
}

QStringList paths(int limit) {
    QFile file(storePath());
    if (!file.open(QIODevice::ReadOnly))
        return {};
    struct Item {
        QString path;
        QString visited;
    };
    QList<Item> items;
    QXmlStreamReader xml(&file);
    while (!xml.atEnd()) {
        if (xml.readNext() != QXmlStreamReader::StartElement || xml.name() != QLatin1String("bookmark"))
            continue;
        const auto attrs = xml.attributes();
        const QUrl url(attrs.value(QLatin1String("href")).toString());
        if (!url.isLocalFile())
            continue;
        const QString local = url.toLocalFile();
        if (local.isEmpty() || !QFileInfo::exists(local))
            continue;
        QString visited = attrs.value(QLatin1String("visited")).toString();
        if (visited.isEmpty())
            visited = attrs.value(QLatin1String("modified")).toString();
        items.append({ local, visited });
    }
    // ISO 8601 timestamps in one zone sort correctly as text.
    std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.visited > b.visited; });
    QStringList result;
    QSet<QString> seen;
    for (const Item& item : std::as_const(items)) {
        if (result.size() >= limit)
            break;
        if (seen.contains(item.path))
            continue;
        seen.insert(item.path);
        result.append(item.path);
    }
    return result;
}

void forget(const QString& path) {
    KRecentDocument::removeFile(QUrl::fromLocalFile(path));
}

} // namespace atlas::recent
