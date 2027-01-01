#include "appcontroller.hpp"

#include "app/cli.hpp"
#include "providers/iconprovider.hpp"
#include "util/format.hpp"
#include "util/qthelpers.hpp"
#include "util/settings.hpp"

#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>

namespace atlas {

namespace {

const QStringList kDefaultColumnOrder = { QStringLiteral("size"), QStringLiteral("type"), QStringLiteral("date"),
    QStringLiteral("perms"), QStringLiteral("origPath"), QStringLiteral("deleted") };

QStringList sanitiseColumnOrder(const QStringList& order) {
    QStringList result;
    for (const QString& key : order) {
        if (kDefaultColumnOrder.contains(key) && !result.contains(key))
            result.append(key);
    }
    for (const QString& key : kDefaultColumnOrder) {
        if (!result.contains(key))
            result.append(key);
    }
    return result;
}

QVariantMap jsonSetting(const QString& key) {
    const auto doc = QJsonDocument::fromJson(settings::value(key).toString().toUtf8());
    return doc.isObject() ? doc.object().toVariantMap() : QVariantMap {};
}

QString toJson(const QVariantMap& map) {
    return QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(map)).toJson(QJsonDocument::Compact));
}

} // namespace

AppController::AppController() {
    m_showHidden = settings::valueWithLegacy(QStringLiteral("session/showHidden"), false).toBool();
    m_opaqueHidden = settings::value(QStringLiteral("preferences/opaqueHidden"), false).toBool();
    m_confirmPermanentDelete = settings::value(QStringLiteral("session/confirmPermanentDelete"), true).toBool();
    m_restoreTabs = settings::value(QStringLiteral("preferences/restoreTabs"), false).toBool();
    m_confirmMoveToTrash = settings::value(QStringLiteral("session/confirmMoveToTrash"), false).toBool();
    m_dateFormat = settings::value(QStringLiteral("preferences/dateFormat"), 1).toInt();
    m_customDateFormat = settings::value(QStringLiteral("preferences/customDateFormat"), QStringLiteral("yyyy-MM-dd hh:mm")).toString();
    m_thumbnailsEnabled = settings::value(QStringLiteral("preferences/thumbnailsEnabled"), true).toBool();
    m_thumbnailMaxMb = settings::value(QStringLiteral("preferences/thumbnailMaxMb"), 0).toInt();
    m_showSizeColumn = settings::value(QStringLiteral("preferences/showSizeColumn"), true).toBool();
    m_showTypeColumn = settings::value(QStringLiteral("preferences/showTypeColumn"), true).toBool();
    m_showDateColumn = settings::value(QStringLiteral("preferences/showDateColumn"), true).toBool();
    m_showPermissionsColumn = settings::value(QStringLiteral("preferences/showPermissionsColumn"), true).toBool();
    m_singleClick = settings::valueWithLegacy(QStringLiteral("session/singleClick"), false).toBool();
    m_dragToScroll = settings::valueWithLegacy(QStringLiteral("session/dragToScroll"), false).toBool();
    m_defaultStartupDirectory = settings::value(QStringLiteral("preferences/startupDirectory"), QStringLiteral("home")).toString();
    m_defaultViewMode = settings::value(QStringLiteral("preferences/defaultViewMode"), 0).toInt();
    m_defaultSortField = settings::value(QStringLiteral("preferences/defaultSortField"), 0).toInt();
    m_defaultSortOrder = settings::value(QStringLiteral("preferences/defaultSortOrder"), 0).toInt();
    m_showDirsFirst = settings::value(QStringLiteral("preferences/showDirsFirst"), true).toBool();
    m_caseSensitiveSort = settings::value(QStringLiteral("preferences/caseSensitiveSort"), false).toBool();
    m_directorySpecificViews = settings::value(QStringLiteral("preferences/directorySpecificViews"), false).toBool();
    m_vimMotions = settings::value(QStringLiteral("preferences/vimMotions"), true).toBool();
    m_showFreeSpace = settings::value(QStringLiteral("preferences/showFreeSpace"), true).toBool();
    m_placesIconSize = settings::value(QStringLiteral("preferences/placesIconSize"), 20).toInt();
    m_iconZoomLevel = settings::value(QStringLiteral("session/iconZoomLevel"), 80).toInt();
    m_sidebarWidth = settings::value(QStringLiteral("session/sidebarWidth"), 230).toInt();
    m_expandableFolders = settings::value(QStringLiteral("preferences/expandableFolders"), false).toBool();
    m_folderItemCount = settings::value(QStringLiteral("preferences/folderItemCount"), 0).toInt();
    m_menuShowSecondaryEditor = settings::value(QStringLiteral("contextMenu/showSecondaryEditor"), true).toBool();
    m_menuShowUploadOnline = settings::value(QStringLiteral("contextMenu/showUploadOnline"), true).toBool();
    m_menuShowSendTo = settings::value(QStringLiteral("contextMenu/showSendTo"), true).toBool();
    m_menuShowCompress = settings::value(QStringLiteral("contextMenu/showCompress"), true).toBool();
    m_menuShowSymlink = settings::value(QStringLiteral("contextMenu/showSymlink"), true).toBool();
    m_menuShowTerminal = settings::value(QStringLiteral("contextMenu/showTerminal"), true).toBool();
    m_menuShowDelete = settings::value(QStringLiteral("contextMenu/showDelete"), true).toBool();
    m_showNetworkSection = settings::value(QStringLiteral("preferences/showNetworkSection"), false).toBool();
    m_scrollSpeed = settings::value(QStringLiteral("preferences/scrollSpeed"), 1.0).toDouble();

    m_iconZoomLevel = qBound(48, m_iconZoomLevel, 180);
    m_sidebarWidth = qBound(160, m_sidebarWidth, 480);
    if (m_scrollSpeed <= 0.05)
        m_scrollSpeed = 1.0;
    m_detailsColumnWidths = jsonSetting(QStringLiteral("preferences/detailsColumnWidths"));
    m_detailsColumnOrder = sanitiseColumnOrder(settings::value(QStringLiteral("preferences/detailsColumnOrder")).toStringList());

    // QJsonObject sorts keys, so after a restart the oldest-first order the
    // 300-entry cap evicts by starts out alphabetical.
    const QByteArray viewsJson = settings::value(QStringLiteral("preferences/directoryViews")).toString().toUtf8();
    m_directoryViews = QJsonDocument::fromJson(viewsJson).object().toVariantMap();
    m_directoryViewOrder = m_directoryViews.keys();

    format::setFolderCountMode(m_folderItemCount);
    format::setCustomDateFormat(m_customDateFormat);
    format::setDateFormat(m_dateFormat);
    format::setThumbnailsEnabled(m_thumbnailsEnabled);
    format::setThumbnailMaxBytes(static_cast<std::int64_t>(m_thumbnailMaxMb) * 1024 * 1024);

    if (cli::options().showHidden)
        setShowHidden(true);
}

void AppController::setShowHidden(bool value) {
    if (m_showHidden == value)
        return;
    settings::set(QStringLiteral("session/showHidden"), value);
    m_showHidden = value;
    Q_EMIT showHiddenChanged();
}

void AppController::setOpaqueHidden(bool value) {
    if (m_opaqueHidden == value)
        return;
    settings::set(QStringLiteral("preferences/opaqueHidden"), value);
    m_opaqueHidden = value;
    Q_EMIT opaqueHiddenChanged();
}

void AppController::setConfirmPermanentDelete(bool value) {
    if (m_confirmPermanentDelete == value)
        return;
    settings::set(QStringLiteral("session/confirmPermanentDelete"), value);
    m_confirmPermanentDelete = value;
    Q_EMIT confirmPermanentDeleteChanged();
}

void AppController::setRestoreTabs(bool value) {
    if (m_restoreTabs == value)
        return;
    settings::set(QStringLiteral("preferences/restoreTabs"), value);
    m_restoreTabs = value;
    Q_EMIT restoreTabsChanged();
}

void AppController::setConfirmMoveToTrash(bool value) {
    if (m_confirmMoveToTrash == value)
        return;
    settings::set(QStringLiteral("session/confirmMoveToTrash"), value);
    m_confirmMoveToTrash = value;
    Q_EMIT confirmMoveToTrashChanged();
}

void AppController::setDateFormat(int value) {
    if (m_dateFormat == value)
        return;
    format::setDateFormat(value);
    settings::set(QStringLiteral("preferences/dateFormat"), value);
    m_dateFormat = value;
    Q_EMIT dateFormatChanged();
}

void AppController::setCustomDateFormat(const QString& value) {
    if (m_customDateFormat == value)
        return;
    format::setCustomDateFormat(value);
    settings::set(QStringLiteral("preferences/customDateFormat"), value);
    m_customDateFormat = value;
    Q_EMIT customDateFormatChanged();
}

void AppController::setThumbnailsEnabled(bool value) {
    if (m_thumbnailsEnabled == value)
        return;
    format::setThumbnailsEnabled(value);
    settings::set(QStringLiteral("preferences/thumbnailsEnabled"), value);
    m_thumbnailsEnabled = value;
    Q_EMIT thumbnailsEnabledChanged();
}

void AppController::setThumbnailMaxMb(int value) {
    if (m_thumbnailMaxMb == value)
        return;
    format::setThumbnailMaxBytes(static_cast<std::int64_t>(value) * 1024 * 1024);
    settings::set(QStringLiteral("preferences/thumbnailMaxMb"), value);
    m_thumbnailMaxMb = value;
    Q_EMIT thumbnailMaxMbChanged();
}

void AppController::setShowSizeColumn(bool value) {
    if (m_showSizeColumn == value)
        return;
    settings::set(QStringLiteral("preferences/showSizeColumn"), value);
    m_showSizeColumn = value;
    Q_EMIT showSizeColumnChanged();
}

void AppController::setShowTypeColumn(bool value) {
    if (m_showTypeColumn == value)
        return;
    settings::set(QStringLiteral("preferences/showTypeColumn"), value);
    m_showTypeColumn = value;
    Q_EMIT showTypeColumnChanged();
}

void AppController::setShowDateColumn(bool value) {
    if (m_showDateColumn == value)
        return;
    settings::set(QStringLiteral("preferences/showDateColumn"), value);
    m_showDateColumn = value;
    Q_EMIT showDateColumnChanged();
}

void AppController::setShowPermissionsColumn(bool value) {
    if (m_showPermissionsColumn == value)
        return;
    settings::set(QStringLiteral("preferences/showPermissionsColumn"), value);
    m_showPermissionsColumn = value;
    Q_EMIT showPermissionsColumnChanged();
}

void AppController::setSingleClick(bool value) {
    if (m_singleClick == value)
        return;
    settings::set(QStringLiteral("session/singleClick"), value);
    m_singleClick = value;
    Q_EMIT singleClickChanged();
}

void AppController::setDragToScroll(bool value) {
    if (m_dragToScroll == value)
        return;
    settings::set(QStringLiteral("session/dragToScroll"), value);
    m_dragToScroll = value;
    Q_EMIT dragToScrollChanged();
}

void AppController::setDefaultStartupDirectory(const QString& value) {
    if (m_defaultStartupDirectory == value)
        return;
    settings::set(QStringLiteral("preferences/startupDirectory"), value);
    m_defaultStartupDirectory = value;
    Q_EMIT defaultStartupDirectoryChanged();
}

void AppController::setDefaultViewMode(int value) {
    if (m_defaultViewMode == value)
        return;
    settings::set(QStringLiteral("preferences/defaultViewMode"), value);
    m_defaultViewMode = value;
    Q_EMIT defaultViewModeChanged();
}

void AppController::setDefaultSortField(int value) {
    if (m_defaultSortField == value)
        return;
    settings::set(QStringLiteral("preferences/defaultSortField"), value);
    m_defaultSortField = value;
    Q_EMIT defaultSortFieldChanged();
}

void AppController::setDefaultSortOrder(int value) {
    if (m_defaultSortOrder == value)
        return;
    settings::set(QStringLiteral("preferences/defaultSortOrder"), value);
    m_defaultSortOrder = value;
    Q_EMIT defaultSortOrderChanged();
}

void AppController::setShowDirsFirst(bool value) {
    if (m_showDirsFirst == value)
        return;
    settings::set(QStringLiteral("preferences/showDirsFirst"), value);
    m_showDirsFirst = value;
    Q_EMIT showDirsFirstChanged();
}

void AppController::setCaseSensitiveSort(bool value) {
    if (m_caseSensitiveSort == value)
        return;
    settings::set(QStringLiteral("preferences/caseSensitiveSort"), value);
    m_caseSensitiveSort = value;
    Q_EMIT caseSensitiveSortChanged();
}

void AppController::setDirectorySpecificViews(bool value) {
    if (m_directorySpecificViews == value)
        return;
    settings::set(QStringLiteral("preferences/directorySpecificViews"), value);
    m_directorySpecificViews = value;
    Q_EMIT directorySpecificViewsChanged();
}

void AppController::setVimMotions(bool value) {
    if (m_vimMotions == value)
        return;
    settings::set(QStringLiteral("preferences/vimMotions"), value);
    m_vimMotions = value;
    Q_EMIT vimMotionsChanged();
}

void AppController::setShowFreeSpace(bool value) {
    if (m_showFreeSpace == value)
        return;
    settings::set(QStringLiteral("preferences/showFreeSpace"), value);
    m_showFreeSpace = value;
    Q_EMIT showFreeSpaceChanged();
}

void AppController::setPlacesIconSize(int value) {
    if (value <= 0)
        return;
    if (m_placesIconSize == value)
        return;
    settings::set(QStringLiteral("preferences/placesIconSize"), value);
    m_placesIconSize = value;
    Q_EMIT placesIconSizeChanged();
}

void AppController::setIconZoomLevel(int value) {
    value = qBound(48, value, 180);
    if (m_iconZoomLevel == value)
        return;
    settings::set(QStringLiteral("session/iconZoomLevel"), value);
    m_iconZoomLevel = value;
    Q_EMIT iconZoomLevelChanged();
}

void AppController::setSidebarWidth(int value) {
    value = qBound(160, value, 480);
    if (m_sidebarWidth == value)
        return;
    settings::set(QStringLiteral("session/sidebarWidth"), value);
    m_sidebarWidth = value;
    Q_EMIT sidebarWidthChanged();
}

void AppController::setExpandableFolders(bool value) {
    if (m_expandableFolders == value)
        return;
    settings::set(QStringLiteral("preferences/expandableFolders"), value);
    m_expandableFolders = value;
    Q_EMIT expandableFoldersChanged();
}

void AppController::setFolderItemCount(int value) {
    if (m_folderItemCount == value)
        return;
    format::setFolderCountMode(value);
    settings::set(QStringLiteral("preferences/folderItemCount"), value);
    m_folderItemCount = value;
    Q_EMIT folderItemCountChanged();
}

void AppController::setMenuShowSecondaryEditor(bool value) {
    if (m_menuShowSecondaryEditor == value)
        return;
    settings::set(QStringLiteral("contextMenu/showSecondaryEditor"), value);
    m_menuShowSecondaryEditor = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setMenuShowUploadOnline(bool value) {
    if (m_menuShowUploadOnline == value)
        return;
    settings::set(QStringLiteral("contextMenu/showUploadOnline"), value);
    m_menuShowUploadOnline = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setMenuShowSendTo(bool value) {
    if (m_menuShowSendTo == value)
        return;
    settings::set(QStringLiteral("contextMenu/showSendTo"), value);
    m_menuShowSendTo = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setMenuShowCompress(bool value) {
    if (m_menuShowCompress == value)
        return;
    settings::set(QStringLiteral("contextMenu/showCompress"), value);
    m_menuShowCompress = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setMenuShowSymlink(bool value) {
    if (m_menuShowSymlink == value)
        return;
    settings::set(QStringLiteral("contextMenu/showSymlink"), value);
    m_menuShowSymlink = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setMenuShowTerminal(bool value) {
    if (m_menuShowTerminal == value)
        return;
    settings::set(QStringLiteral("contextMenu/showTerminal"), value);
    m_menuShowTerminal = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setMenuShowDelete(bool value) {
    if (m_menuShowDelete == value)
        return;
    settings::set(QStringLiteral("contextMenu/showDelete"), value);
    m_menuShowDelete = value;
    Q_EMIT menuPreferencesChanged();
}

void AppController::setShowNetworkSection(bool value) {
    if (m_showNetworkSection == value)
        return;
    settings::set(QStringLiteral("preferences/showNetworkSection"), value);
    m_showNetworkSection = value;
    Q_EMIT showNetworkSectionChanged();
}

void AppController::setScrollSpeed(double value) {
    if (qFuzzyCompare(m_scrollSpeed, value))
        return;
    settings::set(QStringLiteral("preferences/scrollSpeed"), value);
    m_scrollSpeed = value;
    Q_EMIT scrollSpeedChanged();
}

void AppController::triggerIconReload() {
    core::IconImageProvider::clearCache();
    ++m_iconThemeVersion;
    Q_EMIT iconThemeVersionChanged();
}

bool AppController::shiftPressed() const {
    return (native::queryKeyboardModifiers() & Qt::ShiftModifier) != 0;
}

void AppController::setDetailsColumnWidth(const QString& key, int width) {
    const int clamped = qBound(48, width, 800);
    if (m_detailsColumnWidths.value(key).toInt() == clamped && m_detailsColumnWidths.contains(key))
        return;
    m_detailsColumnWidths.insert(key, clamped);
    settings::set(QStringLiteral("preferences/detailsColumnWidths"), toJson(m_detailsColumnWidths));
    Q_EMIT detailsColumnWidthsChanged();
}

void AppController::resetDetailsColumnWidths() {
    if (m_detailsColumnWidths.isEmpty())
        return;
    m_detailsColumnWidths.clear();
    settings::remove(QStringLiteral("preferences/detailsColumnWidths"));
    Q_EMIT detailsColumnWidthsChanged();
}

void AppController::setDetailsColumnOrder(const QStringList& order) {
    const QStringList sanitised = sanitiseColumnOrder(order);
    if (m_detailsColumnOrder == sanitised)
        return;
    settings::set(QStringLiteral("preferences/detailsColumnOrder"), sanitised);
    m_detailsColumnOrder = sanitised;
    Q_EMIT detailsColumnOrderChanged();
}

void AppController::resetDetailsColumnOrder() {
    if (m_detailsColumnOrder == kDefaultColumnOrder)
        return;
    m_detailsColumnOrder = kDefaultColumnOrder;
    settings::remove(QStringLiteral("preferences/detailsColumnOrder"));
    Q_EMIT detailsColumnOrderChanged();
}

QVariantMap AppController::directoryView(const QString& path) const {
    if (!m_directorySpecificViews || path.isEmpty())
        return {};
    return m_directoryViews.value(path).toMap();
}

void AppController::rememberDirectoryView(const QString& path, int viewMode, int sortField, int sortOrder) {
    if (!m_directorySpecificViews || path.isEmpty())
        return;
    const QVariantMap entry { { QStringLiteral("viewMode"), viewMode }, { QStringLiteral("sortField"), sortField },
        { QStringLiteral("sortOrder"), sortOrder } };
    if (m_directoryViews.value(path).toMap() == entry)
        return;
    m_directoryViewOrder.removeAll(path);
    m_directoryViewOrder.append(path);
    m_directoryViews.insert(path, entry);
    while (m_directoryViewOrder.size() > 300)
        m_directoryViews.remove(m_directoryViewOrder.takeFirst());
    settings::set(QStringLiteral("preferences/directoryViews"), toJson(m_directoryViews));
}

void AppController::forgetDirectoryViews() {
    if (m_directoryViews.isEmpty())
        return;
    m_directoryViews.clear();
    m_directoryViewOrder.clear();
    settings::remove(QStringLiteral("preferences/directoryViews"));
}

void AppController::resetScrollSpeed() {
    setScrollSpeed(1.0);
}

} // namespace atlas
