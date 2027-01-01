#include "iconcatalog.hpp"

#include <QFile>

namespace atlas {

IconCatalog::IconCatalog() {
    QFile file(QStringLiteral(":/qt/qml/atlas/assets/material_icons.txt"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (!line.isEmpty())
            m_icons.append(line);
    }
}

QStringList IconCatalog::search(const QString& query, int limit) const {
    const QString q = query.trimmed().toLower();
    limit = qMax(0, limit);
    if (q.isEmpty())
        return limit > 0 ? m_icons.mid(0, limit) : m_icons;
    QStringList exact, prefix, substring;
    for (const QString& icon : m_icons) {
        if (icon == q)
            exact.append(icon);
        else if (icon.startsWith(q))
            prefix.append(icon);
        else if (icon.contains(q))
            substring.append(icon);
        if (limit > 0 && exact.size() + prefix.size() + substring.size() >= limit * 2)
            break;
    }
    QStringList result = exact + prefix + substring;
    if (limit > 0)
        result = result.mid(0, limit);
    return result;
}

} // namespace atlas
