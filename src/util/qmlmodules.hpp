#pragma once

// Whether an optional QML module (QtQuick.Pdf, QMLTermWidget) is installed,
// so the views that import it are offered only when they can load.

#include <QString>

class QObject;

namespace atlas::qmlmodules {

// uriPath is the module's folder under an import path, e.g. "QtQuick/Pdf".
// context, when the QML engine owns it, adds that engine's import paths.
bool installed(const QObject* context, const QString& uriPath);

} // namespace atlas::qmlmodules
