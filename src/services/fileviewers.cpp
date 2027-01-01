#include "fileviewers.hpp"

#include "models/archivemodel.hpp"
#include "services/textfiles.hpp"

#include <QFileInfo>
#include <QMimeDatabase>

namespace atlas {

QString FileViewers::kindFor(const QString& path) const {
    const QFileInfo info(path);
    if (!info.isFile())
        return {};
    if (QMimeDatabase().mimeTypeForFile(info).inherits(QStringLiteral("application/pdf")))
        return QStringLiteral("pdf");
    if (ArchiveModel::canOpen(path))
        return QStringLiteral("archive");
    if (TextFiles::instance()->isText(path))
        return QStringLiteral("text");
    return {};
}

} // namespace atlas
