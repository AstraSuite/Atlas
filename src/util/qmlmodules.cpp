#include "qmlmodules.hpp"

#include <QFile>
#include <QLibraryInfo>
#include <QQmlEngine>

namespace atlas::qmlmodules {

bool installed(const QObject* context, const QString& uriPath) {
    QStringList paths { QLibraryInfo::path(QLibraryInfo::QmlImportsPath) };
    if (QQmlEngine* engine = qmlEngine(context))
        paths += engine->importPathList();
    for (const QString& dir : std::as_const(paths)) {
        if (QFile::exists(dir + QLatin1Char('/') + uriPath + QStringLiteral("/qmldir")))
            return true;
    }
    return false;
}

} // namespace atlas::qmlmodules
