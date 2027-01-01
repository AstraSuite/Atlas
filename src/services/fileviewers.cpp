#include "fileviewers.hpp"

#include "models/archivemodel.hpp"
#include "services/textfiles.hpp"

#include <QFile>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QMimeDatabase>
#include <QQmlEngine>

namespace atlas {

QString FileViewers::kindFor(const QString& path) const {
    const QFileInfo info(path);
    if (!info.isFile())
        return {};
    // QtPdf is optional (on Arch it comes with qt6-webengine); without it
    // PDFs open in their own app.
    static const bool havePdf = [this] {
        QStringList paths { QLibraryInfo::path(QLibraryInfo::QmlImportsPath) };
        if (QQmlEngine* engine = qmlEngine(this))
            paths += engine->importPathList();
        for (const QString& dir : std::as_const(paths)) {
            if (QFile::exists(dir + QStringLiteral("/QtQuick/Pdf/qmldir")))
                return true;
        }
        return false;
    }();
    if (QMimeDatabase().mimeTypeForFile(info).inherits(QStringLiteral("application/pdf")))
        return havePdf ? QStringLiteral("pdf") : QString();
    if (ArchiveModel::canOpen(path))
        return QStringLiteral("archive");
    if (TextFiles::instance()->isText(path))
        return QStringLiteral("text");
    return {};
}

} // namespace atlas
