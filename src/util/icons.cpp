#include "icons.hpp"

#include <QIcon>
#include <QStringList>

namespace atlas::icons {

namespace {

QString url(const QString& name) {
    return QStringLiteral("image://icon/") + name;
}

} // namespace

QString forName(const QString& name, const QString& fallback) {
    if (QIcon::hasThemeIcon(name))
        return url(name);
    if (!fallback.isEmpty() && QIcon::hasThemeIcon(fallback))
        return url(fallback);
    return url(fallback.isEmpty() ? name : fallback);
}

QString forFile(const QString& name, bool isDir, const QString& mimeType) {
    if (isDir) {
        static const QStringList special = { QStringLiteral("Desktop"), QStringLiteral("Documents"), QStringLiteral("Downloads"),
            QStringLiteral("Music"), QStringLiteral("Pictures"), QStringLiteral("Public"), QStringLiteral("Templates"), QStringLiteral("Videos") };
        if (special.contains(name)) {
            const QString icon = QStringLiteral("folder-") + name.toLower();
            if (QIcon::hasThemeIcon(icon))
                return url(icon);
        }
        return url(QStringLiteral("inode-directory"));
    }
    const QString lower = name.toLower();
    if (lower.endsWith(QLatin1String(".bak")) || name.endsWith(QLatin1Char('~')) || lower.endsWith(QLatin1String(".backup"))
        || lower.endsWith(QLatin1String(".old"))) {
        for (const char* icon : { "application-x-backup", "document-revert", "edit-undo", "text-x-generic" }) {
            if (QIcon::hasThemeIcon(QLatin1String(icon)))
                return url(QLatin1String(icon));
        }
    }
    QString mimeIcon = mimeType;
    mimeIcon.replace(QLatin1Char('/'), QLatin1Char('-'));
    if (QIcon::hasThemeIcon(mimeIcon))
        return url(mimeIcon);
    if (QIcon::hasThemeIcon(mimeType))
        return url(mimeType);
    return url(QStringLiteral("application-x-zerosize"));
}

QString glyphForMime(const QString& mime) {
    if (mime.startsWith(QLatin1String("image/")))
        return QStringLiteral("image");
    if (mime.startsWith(QLatin1String("video/")))
        return QStringLiteral("movie");
    if (mime.startsWith(QLatin1String("audio/")))
        return QStringLiteral("audiotrack");
    if (mime.contains(QLatin1String("compressed")) || mime.contains(QLatin1String("zip")) || mime.contains(QLatin1String("tar"))
        || mime.contains(QLatin1String("7z")))
        return QStringLiteral("archive");
    if (mime.contains(QLatin1String("pdf")))
        return QStringLiteral("picture_as_pdf");
    return QStringLiteral("description");
}

} // namespace atlas::icons
