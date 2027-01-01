#pragma once

// MimeService: applications for a file and default handlers, from KService's
// sycoca (the same associations Dolphin and xdg-open use).

#include "util/singleton.hpp"

#include <KService>
#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class MimeService : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(MimeService)

public:
    // Apps declaring the file's type first (isRecommended), then the rest.
    Q_INVOKABLE QVariantList getApplicationsForFile(const QString& filePath) const;
    Q_INVOKABLE QVariantList getAllApplications() const;
    Q_INVOKABLE QVariantMap getDefaultApp(const QString& mimeType) const;
    Q_INVOKABLE QVariantMap getDefaultAppForFile(const QString& filePath) const;
    // desktopFilePath: a .desktop path or desktop file id.
    Q_INVOKABLE void openWith(const QString& filePath, const QString& desktopFilePath) const;
    Q_INVOKABLE bool setDefaultApp(const QString& mimeType, const QString& desktopFileName) const;

    static KService::Ptr findService(const QString& desktopPathOrId);
    static QVariantMap toMap(const KService::Ptr& service);
    // Launches urls with service; terminal apps get a terminal around them.
    static void launch(const KService::Ptr& service, const QList<QUrl>& urls);

private:
    MimeService() = default;
};

} // namespace atlas
