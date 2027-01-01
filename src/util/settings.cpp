#include "settings.hpp"

namespace atlas::settings {

QSettings& store() {
    static QSettings current(QStringLiteral("astra-atlas"), QStringLiteral("atlas"));
    return current;
}

static QSettings& legacy(int scope) {
    static QSettings legacy1(QStringLiteral("caelestia"), QStringLiteral("prism"));
    static QSettings legacy2(QStringLiteral("Caelestia"), QStringLiteral("Prism"));
    switch (scope) {
    case 1:
        return legacy1;
    case 2:
        return legacy2;
    default:
        return store();
    }
}

bool legacyContains(int scope, const QString& key) {
    return legacy(scope).contains(key);
}

QVariant legacyValue(int scope, const QString& key, const QVariant& fallback) {
    return legacy(scope).value(key, fallback);
}

QVariant valueWithLegacy(const QString& key, const QVariant& fallback) {
    for (int scope : { 0, 1, 2 }) {
        if (legacy(scope).contains(key))
            return legacy(scope).value(key);
    }
    return fallback;
}

} // namespace atlas::settings
