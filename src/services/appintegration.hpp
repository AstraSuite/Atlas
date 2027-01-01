#pragma once

// AppIntegration: opening and running files, terminals, new windows, sharing,
// and custom actions (Atlas/Nautilus scripts, detected tools, and KDE/FMA
// service menus).

#include "util/singleton.hpp"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

class QAction;
class QMenu;
class KFileItemActions;

namespace atlas {

class AppIntegration : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(AppIntegration)

public:
    Q_INVOKABLE QVariantList getAppsForFile(const QString& filePath) const;
    Q_INVOKABLE QVariantList getAvailableSharingServices() const;
    Q_INVOKABLE void shareFiles(const QString& serviceId, const QStringList& paths) const;
    Q_INVOKABLE void openWithDefault(const QString& filePath) const;
    Q_INVOKABLE void openWithApp(const QString& execLine, const QString& filePath) const;
    Q_INVOKABLE void openInTerminal(const QString& directoryPath) const;
    Q_INVOKABLE bool isRunnable(const QString& filePath) const;
    Q_INVOKABLE void runExecutable(const QString& filePath, bool inTerminal) const;
    Q_INVOKABLE void openNewWindow(const QString& path = {}) const;
    Q_INVOKABLE QVariantList getCustomActions(const QString& currentDir, const QStringList& selectedPaths, bool isDir, const QString& mimeType);
    Q_INVOKABLE void executeCustomAction(const QString& actionId, const QString& currentDir, const QStringList& selectedPaths) const;
    Q_INVOKABLE void openScriptsFolder() const;
    Q_INVOKABLE QString scriptsFolderPath() const;
    Q_INVOKABLE int handleCustomProtocol(const QString& uri) const;
    Q_INVOKABLE QString getSystemGeometry(int index) const;
    Q_INVOKABLE bool isPapirusAvailable() const;
    Q_INVOKABLE QString currentPapirusColor() const;
    Q_INVOKABLE QStringList availablePapirusColors() const;
    Q_INVOKABLE bool setPapirusColor(const QString& color) const;
    Q_INVOKABLE void reloadIconTheme() const;

private:
    struct CustomAction {
        QString id;
        QString name;
        QString icon;
        QString exec;
        QString target; // "all", "dir" or "file"
        QStringList mimeTypes;
        bool isScript = false;
        bool themeIcon = false;
    };

    AppIntegration() = default;
    void scanCustomActions();
    [[nodiscard]] CustomAction tool(const QString& id, const QString& name, const QString& exec, const QString& target,
        const QString& fallbackCategory) const;

    // KDE service menus, as KFileItemActions lays them out for the current
    // selection; the menu owns the actions until the next query.
    void addServiceMenuActions(const QString& currentDir, const QStringList& selectedPaths, QVariantList& out);

    QList<CustomAction> m_customActions;
    KFileItemActions* m_serviceMenus = nullptr;
    QPointer<QMenu> m_serviceMenu;
    QHash<QString, QPointer<QAction>> m_serviceActions;
};

} // namespace atlas
