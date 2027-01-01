// From caelestia-shell (30089ef7, plugin/src/Caelestia/cutils.hpp), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.
// Trimmed to the pure helpers caelestia's QML components call (clamp,
// dependency, matchesGlob, toLocalFile); the rest needs caelestia-lib.

#pragma once

#include <qobject.h>
#include <qqmlintegration.h>
#include <qurl.h>
#include <qvariant.h>

namespace caelestia::shell {

class CUtils : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    // No-op for declaring variable/expression dependencies in QML bindings
    Q_INVOKABLE static void dependency(const QVariant& value);

    Q_INVOKABLE static bool matchesGlob(const QString& text, const QString& pattern, bool caseSensitive = true);

    Q_INVOKABLE static QString toLocalFile(const QUrl& url);

    Q_INVOKABLE static qreal clamp(qreal value, qreal min, qreal max);
};

} // namespace caelestia::shell
