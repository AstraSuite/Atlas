#pragma once

// TextFiles: reading and saving plain text for the embedded editor.

#include "util/singleton.hpp"

#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class TextFiles : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(TextFiles)

public:
    // Files larger than this open in their own app instead.
    static constexpr qint64 kMaxBytes = 8 * 1024 * 1024;

    // Whether path is text the editor can show: a text/* type (or one that
    // inherits text/plain), small enough, and with no NUL bytes up front.
    Q_INVOKABLE bool isText(const QString& path) const;
    // { ok, text, readOnly, error }.
    Q_INVOKABLE QVariantMap read(const QString& path) const;
    // Saves text to path in one step, so a failed save leaves the old file.
    // Returns an error message, or an empty string.
    Q_INVOKABLE QString write(const QString& path, const QString& text) const;

private:
    TextFiles() = default;
};

} // namespace atlas
