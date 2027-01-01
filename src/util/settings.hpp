#pragma once

// QSettings("astra-atlas", "atlas"), plus read-only access to the two legacy
// Prism stores that some keys still fall back to.

#include <QSettings>
#include <QString>
#include <QVariant>

namespace atlas::settings {

QSettings& store();

inline QVariant value(const QString& key, const QVariant& fallback = {}) {
    return store().value(key, fallback);
}
inline bool contains(const QString& key) {
    return store().contains(key);
}
inline void set(const QString& key, const QVariant& value) {
    store().setValue(key, value);
}
inline void remove(const QString& key) {
    store().remove(key);
}

// scope 0 is the current store; 1 and 2 are ("caelestia", "prism") and
// ("Caelestia", "Prism").
bool legacyContains(int scope, const QString& key);
QVariant legacyValue(int scope, const QString& key, const QVariant& fallback = {});

// The current store, else legacy 1, else legacy 2, else fallback.
QVariant valueWithLegacy(const QString& key, const QVariant& fallback);

} // namespace atlas::settings
