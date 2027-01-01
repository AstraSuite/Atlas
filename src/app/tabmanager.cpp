#include "tabmanager.hpp"

#include "app/cli.hpp"
#include "util/paths.hpp"
#include "util/settings.hpp"

#include <QCoreApplication>
#include <QProcess>

namespace atlas {

namespace {

QString titleFor(const QString& path) {
    if (path == paths::home())
        return QStringLiteral("Home");
    if (path == QLatin1String("/"))
        return QStringLiteral("Root");
    if (paths::isRecent(path))
        return QStringLiteral("Recent");
    if (path.startsWith(QLatin1String("trash:")))
        return QStringLiteral("Trash");
    const QString name = paths::fileName(path);
    if (name.isEmpty()) {
        const QUrl url(path);
        if (!url.host().isEmpty())
            return url.host();
        return path;
    }
    return name;
}

QString expand(const QString& path) {
    return paths::expandPath(path);
}

} // namespace

// ---- TabItem ----

TabItem::TabItem(const QString& initialPath, TabManager* manager)
    : QObject(manager)
    , m_manager(manager) {
    const QString path = initialPath.isEmpty() ? paths::home() : expand(initialPath);
    m_currentPath = path;
    m_splitPath = path;
    m_history = { path };
    m_title = titleFor(path);
}

QString TabItem::splitTitle() const {
    return titleFor(m_splitPath.isEmpty() ? m_currentPath : m_splitPath);
}

void TabItem::updateTitle() {
    const QString title = titleFor(m_activePane == 1 ? m_splitPath : m_currentPath);
    if (title == m_title)
        return;
    m_title = title;
    Q_EMIT titleChanged();
    m_manager->tabChanged(this, { TabManager::TitleRole });
}

void TabItem::setCurrentPath(const QString& path) {
    const QString expanded = expand(path);
    if (expanded.isEmpty() || m_currentPath == expanded)
        return;
    m_currentPath = expanded;
    // Drop forward history and append the new location.
    m_history.resize(m_historyIndex + 1);
    m_history.append(expanded);
    m_historyIndex = m_history.size() - 1;
    Q_EMIT currentPathChanged();
    Q_EMIT historyChanged();
    m_manager->tabChanged(this, { TabManager::PathRole });
    if (m_activePane == 0)
        updateTitle();
    settings::set(QStringLiteral("session/lastPath"), expanded);
    m_manager->saveSession();
}

void TabItem::setSplitPath(const QString& path) {
    const QString expanded = expand(path);
    if (m_splitPath == expanded)
        return;
    m_splitPath = expanded;
    Q_EMIT splitPathChanged();
    m_manager->tabChanged(this, { TabManager::SplitTitleRole, TabManager::SplitPathRole });
    if (m_activePane == 1)
        updateTitle();
}

void TabItem::setIsSplit(bool split) {
    if (m_isSplit == split)
        return;
    m_isSplit = split;
    if (split && m_splitPath.isEmpty()) {
        m_splitPath = m_currentPath;
        Q_EMIT splitPathChanged();
    }
    Q_EMIT isSplitChanged();
    m_manager->tabChanged(this, { TabManager::IsSplitRole });
}

void TabItem::setActivePane(int pane) {
    if (m_activePane == pane)
        return;
    m_activePane = pane;
    Q_EMIT activePaneChanged();
    m_manager->tabChanged(this, { TabManager::ActivePaneRole });
    updateTitle();
}

void TabItem::setViewMode(int mode) {
    if (m_viewMode == mode)
        return;
    m_viewMode = mode;
    Q_EMIT viewModeChanged();
    settings::set(QStringLiteral("session/viewMode"), mode);
}

void TabItem::stepHistory(int delta) {
    m_historyIndex += delta;
    m_currentPath = m_history.at(m_historyIndex);
    Q_EMIT currentPathChanged();
    Q_EMIT historyChanged();
    m_manager->tabChanged(this, { TabManager::PathRole });
    if (m_activePane == 0)
        updateTitle();
}

void TabItem::goBack() {
    if (canGoBack())
        stepHistory(-1);
}

void TabItem::goForward() {
    if (canGoForward())
        stepHistory(1);
}

void TabItem::goUp() {
    const bool split = m_activePane == 1;
    const QString path = split ? m_splitPath : m_currentPath;
    QString up;
    if (paths::isRemote(path)) {
        const QUrl url(path);
        if (url.path().isEmpty() || url.path() == QLatin1String("/"))
            return;
        up = paths::parent(path);
    } else {
        const QString clean = paths::cleanPath(path);
        if (clean.isEmpty() || clean == QLatin1String("/") || !clean.startsWith(QLatin1Char('/')))
            return;
        up = paths::parent(clean);
    }
    if (split)
        setSplitPath(up);
    else
        setCurrentPath(up);
}

// ---- TabManager ----

TabManager::TabManager() {
    const QString home = paths::home();
    const QString startupMode = settings::value(QStringLiteral("preferences/startupDirectory"), QStringLiteral("home")).toString();
    QString startupPath = home;
    if (startupMode == QLatin1String("last")) {
        startupPath = settings::valueWithLegacy(QStringLiteral("session/lastPath"), home).toString();
    } else if (startupMode != QLatin1String("home") && paths::isDir(startupMode)) {
        startupPath = startupMode;
    }
    if (startupPath.isEmpty() || (!paths::isRemote(startupPath) && !paths::isDir(startupPath)))
        startupPath = home;

    // preferences/defaultViewMode, else the last session's view mode.
    const int viewMode = settings::contains(QStringLiteral("preferences/defaultViewMode"))
        ? settings::value(QStringLiteral("preferences/defaultViewMode"), 0).toInt()
        : settings::valueWithLegacy(QStringLiteral("session/viewMode"), 0).toInt();

    QStringList restored;
    if (!cli::options().newWindow && settings::value(QStringLiteral("preferences/restoreTabs"), false).toBool()) {
        for (const QString& path : settings::value(QStringLiteral("session/tabPaths")).toStringList()) {
            if (!path.isEmpty() && (paths::isDir(path) || paths::isRemote(path)))
                restored.append(path);
        }
    }
    if (restored.isEmpty()) {
        addTab(startupPath, true);
    } else {
        for (const QString& path : std::as_const(restored))
            addTab(path, true);
        setCurrentIndex(settings::value(QStringLiteral("session/currentTab"), 0).toInt());
    }
    for (TabItem* tab : std::as_const(m_tabs))
        tab->setViewMode(viewMode);

    // A path given on the command line opens in the current tab.
    if (!cli::options().initialDir.isEmpty()) {
        if (TabItem* tab = currentTab())
            tab->setCurrentPath(cli::options().initialDir);
    }
    if (!cli::options().splitDir.isEmpty()) {
        if (TabItem* tab = currentTab()) {
            tab->setSplitPath(cli::options().splitDir);
            tab->setIsSplit(true);
        }
    }
    m_restoring = false;
    saveSession();
}

TabItem* TabManager::currentTab() const {
    return m_tabs.value(m_currentIndex, nullptr);
}

void TabManager::setCurrentIndex(int index) {
    if (index < 0 || index >= m_tabs.size() || index == m_currentIndex)
        return;
    m_currentIndex = index;
    Q_EMIT currentIndexChanged();
    Q_EMIT currentTabChanged();
    saveSession();
}

void TabManager::tabChanged(TabItem* item, const QList<int>& roles) {
    const qsizetype row = m_tabs.indexOf(item);
    if (row < 0)
        return;
    const QModelIndex idx = index(static_cast<int>(row));
    Q_EMIT dataChanged(idx, idx, roles);
}

void TabManager::saveSession() const {
    // A detached tab's window leaves the main window's session alone.
    if (cli::options().newWindow)
        return;
    if (m_restoring)
        return;
    QStringList tabPaths;
    for (const TabItem* tab : m_tabs)
        tabPaths.append(tab->currentPath());
    settings::set(QStringLiteral("session/tabPaths"), tabPaths);
    settings::set(QStringLiteral("session/currentTab"), m_currentIndex);
}

void TabManager::addTab(const QString& path, bool activate) {
    QString target = path;
    if (target.isEmpty())
        target = currentTab() ? currentTab()->currentPath() : paths::home();
    const int row = static_cast<int>(m_tabs.size());
    beginInsertRows({}, row, row);
    m_tabs.append(new TabItem(target, this));
    endInsertRows();
    Q_EMIT countChanged();
    if (activate)
        setCurrentIndex(row);
    saveSession();
}

void TabManager::newTab(const QString& path, bool activate) {
    addTab(path, activate);
}

void TabManager::closeTab(int index) {
    if (m_tabs.size() <= 1 || index < 0 || index >= m_tabs.size())
        return;
    beginRemoveRows({}, index, index);
    m_tabs.takeAt(index)->deleteLater();
    endRemoveRows();
    if (m_currentIndex >= m_tabs.size()) {
        m_currentIndex = static_cast<int>(m_tabs.size()) - 1;
        Q_EMIT currentIndexChanged();
    } else if (index < m_currentIndex) {
        --m_currentIndex;
        Q_EMIT currentIndexChanged();
    }
    Q_EMIT currentTabChanged();
    Q_EMIT countChanged();
    saveSession();
}

void TabManager::duplicateTab(int index) {
    if (index >= 0 && index < m_tabs.size())
        addTab(m_tabs.at(index)->currentPath(), true);
}

void TabManager::moveTab(int from, int to) {
    const int len = static_cast<int>(m_tabs.size());
    if (from < 0 || from >= len || to < 0 || to >= len || from == to)
        return;
    beginMoveRows({}, from, from, {}, to > from ? to + 1 : to);
    m_tabs.move(from, to);
    endMoveRows();
    int current = m_currentIndex;
    if (current == from)
        current = to;
    else if (from < current && to >= current)
        --current;
    else if (from > current && to <= current)
        ++current;
    if (current != m_currentIndex) {
        m_currentIndex = current;
        Q_EMIT currentIndexChanged();
        Q_EMIT currentTabChanged();
    }
    saveSession();
}

void TabManager::nextTab() {
    if (m_tabs.size() > 1)
        setCurrentIndex((m_currentIndex + 1) % static_cast<int>(m_tabs.size()));
}

void TabManager::prevTab() {
    if (m_tabs.size() > 1)
        setCurrentIndex((m_currentIndex + static_cast<int>(m_tabs.size()) - 1) % static_cast<int>(m_tabs.size()));
}

void TabManager::toggleSplitView() {
    if (TabItem* tab = currentTab())
        tab->setIsSplit(!tab->isSplit());
}

void TabManager::splitTabWith(int tabIndex, const QString& secondaryPath) {
    const int len = static_cast<int>(m_tabs.size());
    if (tabIndex < 0 || tabIndex >= len)
        return;
    if (!secondaryPath.isEmpty()) {
        TabItem* tab = m_tabs.at(tabIndex);
        tab->setSplitPath(secondaryPath);
        tab->setIsSplit(true);
        setCurrentIndex(tabIndex);
        return;
    }
    // Splitting another tab with the current one joins them in a split view.
    if (m_currentIndex != tabIndex && m_currentIndex >= 0 && m_currentIndex < len) {
        TabItem* active = m_tabs.at(m_currentIndex);
        active->setSplitPath(m_tabs.at(tabIndex)->currentPath());
        active->setIsSplit(true);
        closeTab(tabIndex);
        return;
    }
    // Splitting the current tab merges an adjacent one into it.
    if (len > 1) {
        const int other = tabIndex == 0 ? 1 : tabIndex - 1;
        TabItem* active = m_tabs.at(tabIndex);
        active->setSplitPath(m_tabs.at(other)->currentPath());
        active->setIsSplit(true);
        closeTab(other);
        return;
    }
    TabItem* tab = m_tabs.at(tabIndex);
    tab->setSplitPath(tab->currentPath());
    tab->setIsSplit(true);
}

TabItem* TabManager::tabAt(int index) const {
    return m_tabs.value(index, nullptr);
}

bool TabManager::detachTab(int index) {
    TabItem* tab = m_tabs.value(index, nullptr);
    if (!tab || m_tabs.size() < 2)
        return false;
    QStringList args { QStringLiteral("--new-window"), QStringLiteral("--directory"), tab->currentPath() };
    if (tab->isSplit())
        args << QStringLiteral("--split") << tab->splitPath();
    if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), args))
        return false;
    closeTab(index);
    return true;
}

void TabManager::closeSplitPane(int tabIndex, int paneIndex) {
    TabItem* tab = m_tabs.value(tabIndex, nullptr);
    if (!tab)
        return;
    if (paneIndex == 0)
        tab->setCurrentPath(tab->splitPath());
    tab->setIsSplit(false);
    tab->setActivePane(0);
}

int TabManager::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_tabs.size());
}

QVariant TabManager::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tabs.size())
        return {};
    const TabItem* tab = m_tabs.at(index.row());
    switch (role) {
    case TitleRole:
        return tab->title();
    case PathRole:
        return tab->currentPath();
    case IsSplitRole:
        return tab->isSplit();
    case SplitTitleRole:
        return tab->splitTitle();
    case SplitPathRole:
        return tab->splitPath();
    case ActivePaneRole:
        return tab->activePane();
    case TabItemRole:
        return QVariant::fromValue(const_cast<TabItem*>(tab));
    default:
        return {};
    }
}

QHash<int, QByteArray> TabManager::roleNames() const {
    return {
        { TitleRole, "title" },
        { PathRole, "path" },
        { IsSplitRole, "isSplit" },
        { SplitTitleRole, "splitTitle" },
        { SplitPathRole, "splitPath" },
        { ActivePaneRole, "activePane" },
        { TabItemRole, "tabItem" },
    };
}

} // namespace atlas
