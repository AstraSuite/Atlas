#pragma once

// Tabs, each with up to two panes (a split) and its own back/forward history.

#include "util/singleton.hpp"

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class TabManager;

class TabItem : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Tabs are created by TabManager")

    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QString currentPath READ currentPath WRITE setCurrentPath NOTIFY currentPathChanged)
    Q_PROPERTY(QString splitPath READ splitPath WRITE setSplitPath NOTIFY splitPathChanged)
    Q_PROPERTY(QString splitTitle READ splitTitle NOTIFY splitPathChanged)
    Q_PROPERTY(bool isSplit READ isSplit WRITE setIsSplit NOTIFY isSplitChanged)
    Q_PROPERTY(int activePane READ activePane WRITE setActivePane NOTIFY activePaneChanged)
    Q_PROPERTY(int viewMode READ viewMode WRITE setViewMode NOTIFY viewModeChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)

public:
    TabItem(const QString& initialPath, TabManager* manager);

    [[nodiscard]] QString title() const { return m_title; }
    [[nodiscard]] QString currentPath() const { return m_currentPath; }
    [[nodiscard]] QString splitPath() const { return m_splitPath; }
    [[nodiscard]] QString splitTitle() const;
    [[nodiscard]] bool isSplit() const { return m_isSplit; }
    [[nodiscard]] int activePane() const { return m_activePane; }
    [[nodiscard]] int viewMode() const { return m_viewMode; }
    [[nodiscard]] bool canGoBack() const { return m_historyIndex > 0; }
    [[nodiscard]] bool canGoForward() const { return m_historyIndex + 1 < m_history.size(); }

    void setCurrentPath(const QString& path);
    void setSplitPath(const QString& path);
    void setIsSplit(bool split);
    void setActivePane(int pane);
    void setViewMode(int mode);

    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();
    Q_INVOKABLE void goUp();

Q_SIGNALS:
    void titleChanged();
    void currentPathChanged();
    void splitPathChanged();
    void isSplitChanged();
    void activePaneChanged();
    void viewModeChanged();
    void historyChanged();

private:
    void updateTitle();
    void stepHistory(int delta);

    TabManager* m_manager;
    QString m_currentPath;
    QString m_splitPath;
    QString m_title;
    bool m_isSplit = false;
    int m_activePane = 0;
    int m_viewMode = 0;
    QStringList m_history;
    qsizetype m_historyIndex = 0;
};

class TabManager : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(TabManager)

    Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
    Q_PROPERTY(atlas::TabItem* currentTab READ currentTab NOTIFY currentTabChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        PathRole,
        IsSplitRole,
        SplitTitleRole,
        SplitPathRole,
        ActivePaneRole,
        TabItemRole,
    };

    [[nodiscard]] int currentIndex() const { return m_currentIndex; }
    void setCurrentIndex(int index);
    [[nodiscard]] TabItem* currentTab() const;
    [[nodiscard]] int count() const { return static_cast<int>(m_tabs.size()); }

    Q_INVOKABLE void newTab(const QString& path = {}, bool activate = true);
    Q_INVOKABLE void closeTab(int index);
    Q_INVOKABLE void duplicateTab(int index);
    Q_INVOKABLE void moveTab(int from, int to);
    Q_INVOKABLE void nextTab();
    Q_INVOKABLE void prevTab();
    Q_INVOKABLE void toggleSplitView();
    Q_INVOKABLE void splitTabWith(int tabIndex, const QString& secondaryPath);
    Q_INVOKABLE void closeSplitPane(int tabIndex, int paneIndex);
    Q_INVOKABLE atlas::TabItem* tabAt(int index) const;
    // Opens the tab in a new Atlas window and closes it here. Not for the
    // only tab.
    Q_INVOKABLE bool detachTab(int index);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // Called by tabs.
    void tabChanged(TabItem* item, const QList<int>& roles);
    void saveSession() const;

Q_SIGNALS:
    void currentIndexChanged();
    void currentTabChanged();
    void countChanged();

private:
    TabManager();
    void addTab(const QString& path, bool activate);

    QList<TabItem*> m_tabs;
    int m_currentIndex = 0;
    bool m_restoring = true;
};

} // namespace atlas
