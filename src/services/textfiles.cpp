#include "textfiles.hpp"

#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QSaveFile>
#include <QStringDecoder>

namespace atlas {

namespace {

// Text types that don't inherit text/plain in shared-mime-info.
bool isTextMime(const QMimeType& mime) {
    if (mime.inherits(QStringLiteral("text/plain")))
        return true;
    static const QStringList extra {
        QStringLiteral("application/json"), QStringLiteral("application/xml"),
        QStringLiteral("application/javascript"), QStringLiteral("application/x-shellscript"),
        QStringLiteral("application/toml"), QStringLiteral("application/yaml"),
        QStringLiteral("application/x-desktop"), QStringLiteral("application/sql"),
        QStringLiteral("application/x-yaml"), QStringLiteral("application/x-zerosize"),
    };
    for (const QString& name : extra) {
        if (mime.inherits(name))
            return true;
    }
    return false;
}

} // namespace

bool TextFiles::isText(const QString& path) const {
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > kMaxBytes)
        return false;
    if (!isTextMime(QMimeDatabase().mimeTypeForFile(info)))
        return false;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    return !file.read(8192).contains('\0');
}

QVariantMap TextFiles::read(const QString& path) const {
    QVariantMap result { { QStringLiteral("ok"), false } };
    const QFileInfo info(path);
    if (info.size() > kMaxBytes) {
        result[QStringLiteral("error")] = tr("The file is too large to edit here.");
        return result;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        result[QStringLiteral("error")] = file.errorString();
        return result;
    }
    const QByteArray data = file.readAll();
    QStringDecoder decoder(QStringDecoder::Utf8);
    const QString text = decoder(data);
    // Not UTF-8: show it as Latin-1 rather than with replacement marks.
    result[QStringLiteral("text")] = decoder.hasError() ? QString::fromLatin1(data) : text;
    result[QStringLiteral("readOnly")] = !info.isWritable();
    result[QStringLiteral("ok")] = true;
    return result;
}

QString TextFiles::write(const QString& path, const QString& text) const {
    const QFileInfo before(path);
    const auto permissions = before.exists() ? before.permissions() : QFileDevice::Permissions();
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();
    file.write(text.toUtf8());
    if (!file.commit())
        return file.errorString();
    // The saved copy replaces the file; keep its permissions (an executable
    // script stays executable).
    if (permissions)
        QFile::setPermissions(path, permissions);
    return {};
}

} // namespace atlas
