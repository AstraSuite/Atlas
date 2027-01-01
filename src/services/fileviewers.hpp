#pragma once

// FileViewers: which of Atlas's embedded viewers, if any, opens a file.

#include "util/singleton.hpp"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class FileViewers : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(FileViewers)

public:
    // "pdf", "archive", "text", or "" when none of them fits.
    Q_INVOKABLE QString kindFor(const QString& path) const;

private:
    FileViewers() = default;
};

} // namespace atlas
