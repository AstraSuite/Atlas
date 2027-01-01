#include "icons.hpp"

#include <KFileItem>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QIcon>
#include <QStandardPaths>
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

namespace {

// caelestia-shell's folder icons for places the XDG user dirs don't cover
// (components/filedialog/FolderContents.qml, locToIcon), by real path.
const QHash<QString, QString>& wellKnownFolders() {
    static const QHash<QString, QString> table = [] {
        const QString home = QDir::homePath();
        const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        return QHash<QString, QString> {
            { home + QStringLiteral("/Games"), QStringLiteral("folder-games") },
            { home + QStringLiteral("/.steam"), QStringLiteral("folder-steam") },
            { data + QStringLiteral("/Steam"), QStringLiteral("folder-steam") },
            { home + QStringLiteral("/.wine"), QStringLiteral("folder-wine") },
            { home + QStringLiteral("/VirtualBox VMs"), QStringLiteral("folder-vbox") },
            { home + QStringLiteral("/vmware"), QStringLiteral("folder-vmware") },
            { home + QStringLiteral("/Dropbox"), QStringLiteral("folder-dropbox") },
            { home + QStringLiteral("/Nextcloud"), QStringLiteral("folder-nextcloud") },
            { home + QStringLiteral("/OneDrive"), QStringLiteral("folder-onedrive") },
            { home + QStringLiteral("/MEGA"), QStringLiteral("folder-mega") },
            { home + QStringLiteral("/Sync"), QStringLiteral("folder-syncthing") },
        };
    }();
    return table;
}

bool isGeneric(const QString& name) {
    return name.isEmpty() || name == QLatin1String("folder") || name == QLatin1String("inode-directory");
}

} // namespace

QString forItem(const KFileItem& item) {
    const QString name = item.iconName();
    if (!item.isDir()) {
        // Desktop entries carry their own Icon=; everything else goes by type.
        if (item.mimetype() == QLatin1String("application/x-desktop") && !name.isEmpty()) {
            if (QFileInfo(name).isAbsolute())
                return url(name);
            return forName(name, QStringLiteral("application-x-desktop"));
        }
        return forFile(item.name(), false, item.mimetype());
    }

    // A .directory Icon= may name a file instead of a theme icon.
    if (QFileInfo(name).isAbsolute() && QFileInfo::exists(name))
        return url(name);
    if (!isGeneric(name) && QIcon::hasThemeIcon(name))
        return url(name);

    const QString path = item.localPath();
    if (const auto it = wellKnownFolders().constFind(path); it != wellKnownFolders().constEnd() && QIcon::hasThemeIcon(*it))
        return url(*it);
    if (item.name() == QLatin1String(".git") && QIcon::hasThemeIcon(QStringLiteral("folder-git")))
        return url(QStringLiteral("folder-git"));
    if (item.name() == QLatin1String(".github") && QIcon::hasThemeIcon(QStringLiteral("folder-github")))
        return url(QStringLiteral("folder-github"));
    return url(QStringLiteral("inode-directory"));
}

QString forFile(const QString& name, bool isDir, const QString& mimeType) {
    if (isDir)
        return url(QStringLiteral("inode-directory"));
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
