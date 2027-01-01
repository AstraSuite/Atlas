#include "paths.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>

namespace atlas::paths {

QString home() {
    const QString h = qEnvironmentVariable("HOME");
    return h.isEmpty() ? QStringLiteral("/") : h;
}

QString userDir(const QString& key, const QString& fallback) {
    const QString configHome = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    QFile file(configHome + QStringLiteral("/user-dirs.dirs"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            const QString line = in.readLine().trimmed();
            if (!line.startsWith(key + QLatin1Char('=')))
                continue;
            QString value = line.mid(key.size() + 1).trimmed();
            if (value.startsWith(QLatin1Char('"')))
                value = value.mid(1);
            if (value.endsWith(QLatin1Char('"')))
                value.chop(1);
            value.replace(QStringLiteral("$HOME"), home());
            if (value.startsWith(QLatin1Char('/')))
                return cleanPath(value);
        }
    }
    return home() + QLatin1Char('/') + fallback;
}

QString templates() {
    return userDir(QStringLiteral("XDG_TEMPLATES_DIR"), QStringLiteral("Templates"));
}

QString cleanPath(const QString& path) {
    if (path.isEmpty())
        return {};
    if (isRemote(path))
        return path;
    return QDir::cleanPath(path);
}

QString fileName(const QString& path) {
    QString p = path;
    while (p.size() > 1 && p.endsWith(QLatin1Char('/')))
        p.chop(1);
    if (isRemote(p))
        return QUrl(p).fileName();
    return p.mid(p.lastIndexOf(QLatin1Char('/')) + 1);
}

QString parent(const QString& path) {
    if (isRemote(path)) {
        const QUrl url(path);
        return url.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash).toString();
    }
    const QString p = cleanPath(path);
    const qsizetype i = p.lastIndexOf(QLatin1Char('/'));
    if (i == 0)
        return QStringLiteral("/");
    if (i < 0)
        return QStringLiteral(".");
    return p.left(i);
}

bool isDir(const QString& path) {
    return !path.isEmpty() && QFileInfo(path).isDir();
}

bool exists(const QString& path) {
    return !path.isEmpty() && (QFileInfo::exists(path) || QFileInfo(path).isSymLink());
}

bool isRecent(const QString& location) {
    return location.startsWith(QLatin1String("recent:")) || location.startsWith(QLatin1String("recentlyused:"));
}

bool isRemote(const QString& location) {
    if (location.startsWith(QLatin1Char('/')) || location.isEmpty())
        return false;
    static const QRegularExpression scheme(QStringLiteral("^[A-Za-z][A-Za-z0-9+.-]*:"));
    return scheme.match(location).hasMatch();
}

QUrl toUrl(const QString& location) {
    if (isRecent(location))
        return QUrl(QStringLiteral("recentlyused:/files"));
    if (location.startsWith(QLatin1String("file:")))
        return QUrl(location);
    if (isRemote(location))
        return QUrl(location);
    return QUrl::fromLocalFile(location);
}

QString fromUrl(const QUrl& url) {
    if (url.isLocalFile())
        return cleanPath(url.toLocalFile());
    if (url.scheme() == QLatin1String("recentlyused"))
        return recentLocation();
    return url.toString();
}

QString fromString(const QString& pathOrUrl) {
    if (pathOrUrl.startsWith(QLatin1String("file:")))
        return fromUrl(QUrl(pathOrUrl));
    return pathOrUrl;
}

QString expandPath(const QString& input, const QString& currentDir) {
    QString p = input.trimmed();
    if (p.isEmpty())
        return p;
    if (p.startsWith(QLatin1String("file://")))
        p = QUrl(p).toLocalFile();
    if (isRemote(p))
        return p;

    const QString h = home();
    if (p == QLatin1String("~") || p == QLatin1String("~/")) {
        p = h;
    } else if (p.startsWith(QLatin1String("~/"))) {
        p = h + p.mid(1);
    } else if (p.startsWith(QLatin1Char('~'))) {
        const QString rest = p.mid(1);
        const qsizetype slash = rest.indexOf(QLatin1Char('/'));
        const QString first = slash < 0 ? rest : rest.left(slash);
        const QString tail = slash < 0 ? QString() : rest.mid(slash);
        const QString other = QStringLiteral("/home/") + first;
        p = (!first.isEmpty() && isDir(other)) ? other + tail : h + QLatin1Char('/') + first + tail;
    }

    static const QRegularExpression env(QStringLiteral(R"(\$(?:([A-Za-z_][A-Za-z0-9_]*)|\{([A-Za-z_][A-Za-z0-9_]*)\}))"));
    for (int guard = 0; guard < 64; ++guard) {
        const auto m = env.match(p);
        if (!m.hasMatch())
            break;
        const QString name = m.captured(1).isEmpty() ? m.captured(2) : m.captured(1);
        QString value = qEnvironmentVariable(name.toUtf8().constData());
        if (value.isEmpty() && name.compare(QLatin1String("home"), Qt::CaseInsensitive) == 0)
            value = h;
        p.replace(m.capturedStart(), m.capturedLength(), value);
    }

    if (!p.startsWith(QLatin1Char('/')) && !currentDir.isEmpty() && !isRemote(currentDir))
        p = currentDir + QLatin1Char('/') + p;
    const bool trailing = p.endsWith(QLatin1Char('/'));
    p = QDir::cleanPath(p);
    if (trailing && !p.endsWith(QLatin1Char('/')))
        p += QLatin1Char('/');
    return p;
}

QString shortenHome(const QString& path) {
    const QString h = home();
    if (path.startsWith(h))
        return QLatin1Char('~') + path.mid(h.size());
    return path;
}

} // namespace atlas::paths
