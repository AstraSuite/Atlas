#include "fileviewers.hpp"

#include "models/archivemodel.hpp"
#include "services/textfiles.hpp"
#include "util/qmlmodules.hpp"

#include <QFileInfo>
#include <QMimeDatabase>

namespace atlas {

QString FileViewers::kindFor(const QString& path) const {
    const QFileInfo info(path);
    if (!info.isFile())
        return {};
    // QtPdf is optional (on Arch it comes with qt6-webengine); without it
    // PDFs open in their own app.
    static const bool havePdf = qmlmodules::installed(this, QStringLiteral("QtQuick/Pdf"));
    if (QMimeDatabase().mimeTypeForFile(info).inherits(QStringLiteral("application/pdf")))
        return havePdf ? QStringLiteral("pdf") : QString();
    if (ArchiveModel::canOpen(path))
        return QStringLiteral("archive");
    if (TextFiles::instance()->isText(path))
        return QStringLiteral("text");
    return {};
}

} // namespace atlas
