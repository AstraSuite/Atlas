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

// caelestia-shell's folder icons by real path, the XDG user folders
// included (components/filedialog/FolderContents.qml, locToIcon), each
// shown as the theme's folder-<name>.
const QHash<QString, QString>& wellKnownFolders() {
    static const QHash<QString, QString> table = [] {
        const auto loc = [](QStandardPaths::StandardLocation l) {
            return QStandardPaths::writableLocation(l);
        };
        const QString home = QDir::homePath();
        QHash<QString, QString> t {
            { home, QStringLiteral("home") },
            { loc(QStandardPaths::DesktopLocation), QStringLiteral("desktop") },
            { loc(QStandardPaths::DocumentsLocation), QStringLiteral("documents") },
            { loc(QStandardPaths::DownloadLocation), QStringLiteral("downloads") },
            { loc(QStandardPaths::MusicLocation), QStringLiteral("music") },
            { loc(QStandardPaths::PicturesLocation), QStringLiteral("pictures") },
            { loc(QStandardPaths::PublicShareLocation), QStringLiteral("public") },
            { loc(QStandardPaths::TemplatesLocation), QStringLiteral("templates") },
            { loc(QStandardPaths::MoviesLocation), QStringLiteral("videos") },
            { home + QStringLiteral("/Games"), QStringLiteral("games") },
            { home + QStringLiteral("/.steam"), QStringLiteral("steam") },
            { loc(QStandardPaths::GenericDataLocation) + QStringLiteral("/Steam"), QStringLiteral("steam") },
            { home + QStringLiteral("/.wine"), QStringLiteral("wine") },
            { home + QStringLiteral("/VirtualBox VMs"), QStringLiteral("vbox") },
            { home + QStringLiteral("/vmware"), QStringLiteral("vmware") },
            { home + QStringLiteral("/Dropbox"), QStringLiteral("dropbox") },
            { home + QStringLiteral("/Nextcloud"), QStringLiteral("nextcloud") },
            { home + QStringLiteral("/OneDrive"), QStringLiteral("onedrive") },
            { home + QStringLiteral("/MEGA"), QStringLiteral("mega") },
            { home + QStringLiteral("/Sync"), QStringLiteral("syncthing") },
        };
        // An XDG dir set to $HOME itself must not take home's icon away.
        t.insert(home, QStringLiteral("home"));
        return t;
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

    // caelestia-shell's order: its table of known places, then .git and
    // .github. Other folders may still name an icon in a .directory file.
    const QString path = item.localPath();
    if (const auto it = wellKnownFolders().constFind(path); it != wellKnownFolders().constEnd()) {
        const QString icon = QStringLiteral("folder-") + *it;
        if (QIcon::hasThemeIcon(icon))
            return url(icon);
    }
    if (item.name() == QLatin1String(".git") && QIcon::hasThemeIcon(QStringLiteral("folder-git")))
        return url(QStringLiteral("folder-git"));
    if (item.name() == QLatin1String(".github") && QIcon::hasThemeIcon(QStringLiteral("folder-github")))
        return url(QStringLiteral("folder-github"));

    if (QFileInfo(name).isAbsolute() && QFileInfo::exists(name))
        return url(name);
    if (!isGeneric(name) && QIcon::hasThemeIcon(name))
        return url(name);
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
