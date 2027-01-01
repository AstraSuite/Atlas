#include "mimeservice.hpp"

#include "util/paths.hpp"
#include "util/process.hpp"

#include <KApplicationTrader>
#include <KIO/ApplicationLauncherJob>
#include <KShell>
#include <KSycoca>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QSet>

namespace atlas {

namespace {

QString mimeFor(const QString& filePath) {
    const QUrl url = paths::toUrl(filePath);
    if (url.isLocalFile())
        return QMimeDatabase().mimeTypeForFile(url.toLocalFile()).name();
    return QMimeDatabase().mimeTypeForUrl(url).name();
}

} // namespace

KService::Ptr MimeService::findService(const QString& desktopPathOrId) {
    if (desktopPathOrId.isEmpty())
        return {};
    if (desktopPathOrId.startsWith(QLatin1Char('/'))) {
        if (auto service = KService::serviceByDesktopPath(desktopPathOrId))
            return service;
        // Not in sycoca (e.g. a file just written): read it directly.
        if (QFileInfo::exists(desktopPathOrId))
            return KService::Ptr(new KService(desktopPathOrId));
    }
    if (auto service = KService::serviceByStorageId(desktopPathOrId))
        return service;
    return KService::serviceByStorageId(QFileInfo(desktopPathOrId).fileName());
}

QVariantMap MimeService::toMap(const KService::Ptr& service) {
    if (!service)
        return {};
    return {
        { QStringLiteral("id"), service->storageId() },
        { QStringLiteral("path"), service->entryPath() },
        { QStringLiteral("name"), service->name() },
        { QStringLiteral("exec"), service->exec() },
        { QStringLiteral("icon"), service->icon().isEmpty() ? QStringLiteral("application-x-executable") : service->icon() },
        { QStringLiteral("comment"), service->comment() },
        { QStringLiteral("mimeTypes"), service->mimeTypes() },
        { QStringLiteral("noDisplay"), service->noDisplay() },
        { QStringLiteral("terminal"), service->terminal() },
    };
}

void MimeService::launch(const KService::Ptr& service, const QList<QUrl>& urls) {
    if (!service)
        return;
    if (service->terminal() && !process::useKdeTerminal()) {
        // KIO only knows KDE's terminal setting; without one, Atlas honours
        // $TERMINAL and finds an installed terminal itself.
        QString exec = service->exec();
        for (const char* code : { "%f", "%F", "%u", "%U", "%d", "%D", "%n", "%N", "%i", "%c", "%k", "%v", "%m" })
            exec.remove(QLatin1String(code));
        QStringList args = KShell::splitArgs(exec.trimmed());
        if (args.isEmpty())
            return;
        for (const QUrl& url : urls)
            args.append(url.isLocalFile() ? url.toLocalFile() : url.toString());
        process::openTerminal({}, args);
        return;
    }
    auto* job = new KIO::ApplicationLauncherJob(service);
    job->setUrls(urls);
    job->setUiDelegate(nullptr);
    job->start();
}

QVariantList MimeService::getAllApplications() const {
    QVariantList out;
    const auto services = KApplicationTrader::query([](const KService::Ptr& s) { return !s->noDisplay(); });
    for (const auto& service : services)
        out.append(toMap(service));
    return out;
}

QVariantList MimeService::getApplicationsForFile(const QString& filePath) const {
    const QString mime = mimeFor(filePath);
    QVariantList recommended;
    QVariantList others;
    QSet<QString> seen;
    // Includes NoDisplay handlers that declare the type (swappy ships one).
    for (const auto& service : KApplicationTrader::queryByMimeType(mime)) {
        if (seen.contains(service->storageId()))
            continue;
        seen.insert(service->storageId());
        QVariantMap entry = toMap(service);
        entry.insert(QStringLiteral("isRecommended"), true);
        recommended.append(entry);
    }
    for (const auto& service : KApplicationTrader::query([](const KService::Ptr& s) { return !s->noDisplay(); })) {
        if (seen.contains(service->storageId()))
            continue;
        seen.insert(service->storageId());
        QVariantMap entry = toMap(service);
        entry.insert(QStringLiteral("isRecommended"), false);
        others.append(entry);
    }
    std::sort(others.begin(), others.end(), [](const QVariant& a, const QVariant& b) {
        return a.toMap().value(QStringLiteral("name")).toString().compare(b.toMap().value(QStringLiteral("name")).toString(), Qt::CaseInsensitive) < 0;
    });
    return recommended + others;
}

QVariantMap MimeService::getDefaultApp(const QString& mimeType) const {
    if (mimeType.isEmpty())
        return {};
    return toMap(KApplicationTrader::preferredService(mimeType));
}

QVariantMap MimeService::getDefaultAppForFile(const QString& filePath) const {
    if (filePath.isEmpty())
        return {};
    return getDefaultApp(mimeFor(filePath));
}

void MimeService::openWith(const QString& filePath, const QString& desktopFilePath) const {
    launch(findService(desktopFilePath), { paths::toUrl(filePath) });
}

bool MimeService::setDefaultApp(const QString& mimeType, const QString& desktopFileName) const {
    if (mimeType.isEmpty() || desktopFileName.isEmpty())
        return false;
    const KService::Ptr service = findService(desktopFileName);
    if (!service)
        return false;
    // Register the default for every type in the same group the app
    // declares (all image/* for an image viewer), so one choice covers each
    // extension it supports.
    QStringList mimes { mimeType };
    const QString group = mimeType.section(QLatin1Char('/'), 0, 0) + QLatin1Char('/');
    for (const QString& m : service->mimeTypes()) {
        if (m == QLatin1String("*/*") || m == QLatin1String("application/octet-stream"))
            continue;
        if (m.startsWith(group) && !mimes.contains(m))
            mimes.append(m);
    }
    for (const QString& m : std::as_const(mimes))
        KApplicationTrader::setPreferredService(m, service);
    KSycoca::self()->ensureCacheValid();
    return true;
}

} // namespace atlas
