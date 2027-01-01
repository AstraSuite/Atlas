#pragma once

// Searchable Material Symbols names, for the icon picker.

#include "util/singleton.hpp"

#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class IconCatalog : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(IconCatalog)

    Q_PROPERTY(int totalIcons READ totalIcons CONSTANT)

public:
    [[nodiscard]] int totalIcons() const { return static_cast<int>(m_icons.size()); }

    // Exact match first, then prefix matches, then substring matches.
    Q_INVOKABLE QStringList search(const QString& query, int limit) const;
    Q_INVOKABLE QStringList getAllIcons() const { return m_icons; }

private:
    IconCatalog();
    QStringList m_icons;
};

} // namespace atlas
