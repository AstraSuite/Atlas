#pragma once

// AppController: preferences and remembered UI state, persisted to
// QSettings("astra-atlas", "atlas"). Every plain preference is a property
// with a setter that stores it; see appcontroller.cpp for the side effects
// some of them have.

#include "util/singleton.hpp"

#include <QObject>
#include <QStringList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class AppController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(AppController)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    Q_PROPERTY(bool opaqueHidden READ opaqueHidden WRITE setOpaqueHidden NOTIFY opaqueHiddenChanged)
    Q_PROPERTY(bool confirmPermanentDelete READ confirmPermanentDelete WRITE setConfirmPermanentDelete NOTIFY confirmPermanentDeleteChanged)
    Q_PROPERTY(bool restoreTabs READ restoreTabs WRITE setRestoreTabs NOTIFY restoreTabsChanged)
    Q_PROPERTY(bool confirmMoveToTrash READ confirmMoveToTrash WRITE setConfirmMoveToTrash NOTIFY confirmMoveToTrashChanged)
    Q_PROPERTY(int dateFormat READ dateFormat WRITE setDateFormat NOTIFY dateFormatChanged)
    Q_PROPERTY(QString customDateFormat READ customDateFormat WRITE setCustomDateFormat NOTIFY customDateFormatChanged)
    Q_PROPERTY(bool thumbnailsEnabled READ thumbnailsEnabled WRITE setThumbnailsEnabled NOTIFY thumbnailsEnabledChanged)
    Q_PROPERTY(int thumbnailMaxMb READ thumbnailMaxMb WRITE setThumbnailMaxMb NOTIFY thumbnailMaxMbChanged)
    Q_PROPERTY(bool showSizeColumn READ showSizeColumn WRITE setShowSizeColumn NOTIFY showSizeColumnChanged)
    Q_PROPERTY(bool showTypeColumn READ showTypeColumn WRITE setShowTypeColumn NOTIFY showTypeColumnChanged)
    Q_PROPERTY(bool showDateColumn READ showDateColumn WRITE setShowDateColumn NOTIFY showDateColumnChanged)
    Q_PROPERTY(bool showPermissionsColumn READ showPermissionsColumn WRITE setShowPermissionsColumn NOTIFY showPermissionsColumnChanged)
    Q_PROPERTY(bool singleClick READ singleClick WRITE setSingleClick NOTIFY singleClickChanged)
    Q_PROPERTY(bool dragToScroll READ dragToScroll WRITE setDragToScroll NOTIFY dragToScrollChanged)
    Q_PROPERTY(QString defaultStartupDirectory READ defaultStartupDirectory WRITE setDefaultStartupDirectory NOTIFY defaultStartupDirectoryChanged)
    Q_PROPERTY(int defaultViewMode READ defaultViewMode WRITE setDefaultViewMode NOTIFY defaultViewModeChanged)
    Q_PROPERTY(int defaultSortField READ defaultSortField WRITE setDefaultSortField NOTIFY defaultSortFieldChanged)
    Q_PROPERTY(int defaultSortOrder READ defaultSortOrder WRITE setDefaultSortOrder NOTIFY defaultSortOrderChanged)
    Q_PROPERTY(bool showDirsFirst READ showDirsFirst WRITE setShowDirsFirst NOTIFY showDirsFirstChanged)
    Q_PROPERTY(bool caseSensitiveSort READ caseSensitiveSort WRITE setCaseSensitiveSort NOTIFY caseSensitiveSortChanged)
    Q_PROPERTY(bool directorySpecificViews READ directorySpecificViews WRITE setDirectorySpecificViews NOTIFY directorySpecificViewsChanged)
    Q_PROPERTY(bool vimMotions READ vimMotions WRITE setVimMotions NOTIFY vimMotionsChanged)
    Q_PROPERTY(bool showFreeSpace READ showFreeSpace WRITE setShowFreeSpace NOTIFY showFreeSpaceChanged)
    Q_PROPERTY(int placesIconSize READ placesIconSize WRITE setPlacesIconSize NOTIFY placesIconSizeChanged)
    Q_PROPERTY(int iconZoomLevel READ iconZoomLevel WRITE setIconZoomLevel NOTIFY iconZoomLevelChanged)
    Q_PROPERTY(int sidebarWidth READ sidebarWidth WRITE setSidebarWidth NOTIFY sidebarWidthChanged)
    Q_PROPERTY(bool expandableFolders READ expandableFolders WRITE setExpandableFolders NOTIFY expandableFoldersChanged)
    Q_PROPERTY(int folderItemCount READ folderItemCount WRITE setFolderItemCount NOTIFY folderItemCountChanged)
    Q_PROPERTY(bool menuShowSecondaryEditor READ menuShowSecondaryEditor WRITE setMenuShowSecondaryEditor NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool menuShowUploadOnline READ menuShowUploadOnline WRITE setMenuShowUploadOnline NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool menuShowSendTo READ menuShowSendTo WRITE setMenuShowSendTo NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool menuShowCompress READ menuShowCompress WRITE setMenuShowCompress NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool menuShowSymlink READ menuShowSymlink WRITE setMenuShowSymlink NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool menuShowTerminal READ menuShowTerminal WRITE setMenuShowTerminal NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool menuShowDelete READ menuShowDelete WRITE setMenuShowDelete NOTIFY menuPreferencesChanged)
    Q_PROPERTY(bool showNetworkSection READ showNetworkSection WRITE setShowNetworkSection NOTIFY showNetworkSectionChanged)
    Q_PROPERTY(double scrollSpeed READ scrollSpeed WRITE setScrollSpeed NOTIFY scrollSpeedChanged)
    Q_PROPERTY(QVariantMap detailsColumnWidths READ detailsColumnWidths NOTIFY detailsColumnWidthsChanged)
    Q_PROPERTY(QStringList detailsColumnOrder READ detailsColumnOrder NOTIFY detailsColumnOrderChanged)
    Q_PROPERTY(int iconThemeVersion READ iconThemeVersion NOTIFY iconThemeVersionChanged)

public:
    [[nodiscard]] bool showHidden() const { return m_showHidden; }
    void setShowHidden(bool value);
    [[nodiscard]] bool opaqueHidden() const { return m_opaqueHidden; }
    void setOpaqueHidden(bool value);
    [[nodiscard]] bool confirmPermanentDelete() const { return m_confirmPermanentDelete; }
    void setConfirmPermanentDelete(bool value);
    [[nodiscard]] bool restoreTabs() const { return m_restoreTabs; }
    void setRestoreTabs(bool value);
    [[nodiscard]] bool confirmMoveToTrash() const { return m_confirmMoveToTrash; }
    void setConfirmMoveToTrash(bool value);
    [[nodiscard]] int dateFormat() const { return m_dateFormat; }
    void setDateFormat(int value);
    [[nodiscard]] QString customDateFormat() const { return m_customDateFormat; }
    void setCustomDateFormat(const QString& value);
    [[nodiscard]] bool thumbnailsEnabled() const { return m_thumbnailsEnabled; }
    void setThumbnailsEnabled(bool value);
    [[nodiscard]] int thumbnailMaxMb() const { return m_thumbnailMaxMb; }
    void setThumbnailMaxMb(int value);
    [[nodiscard]] bool showSizeColumn() const { return m_showSizeColumn; }
    void setShowSizeColumn(bool value);
    [[nodiscard]] bool showTypeColumn() const { return m_showTypeColumn; }
    void setShowTypeColumn(bool value);
    [[nodiscard]] bool showDateColumn() const { return m_showDateColumn; }
    void setShowDateColumn(bool value);
    [[nodiscard]] bool showPermissionsColumn() const { return m_showPermissionsColumn; }
    void setShowPermissionsColumn(bool value);
    [[nodiscard]] bool singleClick() const { return m_singleClick; }
    void setSingleClick(bool value);
    [[nodiscard]] bool dragToScroll() const { return m_dragToScroll; }
    void setDragToScroll(bool value);
    [[nodiscard]] QString defaultStartupDirectory() const { return m_defaultStartupDirectory; }
    void setDefaultStartupDirectory(const QString& value);
    [[nodiscard]] int defaultViewMode() const { return m_defaultViewMode; }
    void setDefaultViewMode(int value);
    [[nodiscard]] int defaultSortField() const { return m_defaultSortField; }
    void setDefaultSortField(int value);
    [[nodiscard]] int defaultSortOrder() const { return m_defaultSortOrder; }
    void setDefaultSortOrder(int value);
    [[nodiscard]] bool showDirsFirst() const { return m_showDirsFirst; }
    void setShowDirsFirst(bool value);
    [[nodiscard]] bool caseSensitiveSort() const { return m_caseSensitiveSort; }
    void setCaseSensitiveSort(bool value);
    [[nodiscard]] bool directorySpecificViews() const { return m_directorySpecificViews; }
    void setDirectorySpecificViews(bool value);
    [[nodiscard]] bool vimMotions() const { return m_vimMotions; }
    void setVimMotions(bool value);
    [[nodiscard]] bool showFreeSpace() const { return m_showFreeSpace; }
    void setShowFreeSpace(bool value);
    [[nodiscard]] int placesIconSize() const { return m_placesIconSize; }
    void setPlacesIconSize(int value);
    [[nodiscard]] int iconZoomLevel() const { return m_iconZoomLevel; }
    void setIconZoomLevel(int value);
    [[nodiscard]] int sidebarWidth() const { return m_sidebarWidth; }
    void setSidebarWidth(int value);
    [[nodiscard]] bool expandableFolders() const { return m_expandableFolders; }
    void setExpandableFolders(bool value);
    [[nodiscard]] int folderItemCount() const { return m_folderItemCount; }
    void setFolderItemCount(int value);
    [[nodiscard]] bool menuShowSecondaryEditor() const { return m_menuShowSecondaryEditor; }
    void setMenuShowSecondaryEditor(bool value);
    [[nodiscard]] bool menuShowUploadOnline() const { return m_menuShowUploadOnline; }
    void setMenuShowUploadOnline(bool value);
    [[nodiscard]] bool menuShowSendTo() const { return m_menuShowSendTo; }
    void setMenuShowSendTo(bool value);
    [[nodiscard]] bool menuShowCompress() const { return m_menuShowCompress; }
    void setMenuShowCompress(bool value);
    [[nodiscard]] bool menuShowSymlink() const { return m_menuShowSymlink; }
    void setMenuShowSymlink(bool value);
    [[nodiscard]] bool menuShowTerminal() const { return m_menuShowTerminal; }
    void setMenuShowTerminal(bool value);
    [[nodiscard]] bool menuShowDelete() const { return m_menuShowDelete; }
    void setMenuShowDelete(bool value);
    [[nodiscard]] bool showNetworkSection() const { return m_showNetworkSection; }
    void setShowNetworkSection(bool value);
    [[nodiscard]] double scrollSpeed() const { return m_scrollSpeed; }
    void setScrollSpeed(double value);

    [[nodiscard]] QVariantMap detailsColumnWidths() const { return m_detailsColumnWidths; }
    [[nodiscard]] QStringList detailsColumnOrder() const { return m_detailsColumnOrder; }
    [[nodiscard]] int iconThemeVersion() const { return m_iconThemeVersion; }

    Q_INVOKABLE void triggerIconReload();
    Q_INVOKABLE bool shiftPressed() const;
    Q_INVOKABLE void setDetailsColumnWidth(const QString& key, int width);
    Q_INVOKABLE void resetDetailsColumnWidths();
    Q_INVOKABLE void setDetailsColumnOrder(const QStringList& order);
    Q_INVOKABLE void resetDetailsColumnOrder();
    Q_INVOKABLE QVariantMap directoryView(const QString& path) const;
    Q_INVOKABLE void rememberDirectoryView(const QString& path, int viewMode, int sortField, int sortOrder);
    Q_INVOKABLE void forgetDirectoryViews();
    Q_INVOKABLE void resetScrollSpeed();

Q_SIGNALS:
    void showHiddenChanged();
    void opaqueHiddenChanged();
    void confirmPermanentDeleteChanged();
    void restoreTabsChanged();
    void confirmMoveToTrashChanged();
    void dateFormatChanged();
    void customDateFormatChanged();
    void thumbnailsEnabledChanged();
    void thumbnailMaxMbChanged();
    void showSizeColumnChanged();
    void showTypeColumnChanged();
    void showDateColumnChanged();
    void showPermissionsColumnChanged();
    void singleClickChanged();
    void dragToScrollChanged();
    void defaultStartupDirectoryChanged();
    void defaultViewModeChanged();
    void defaultSortFieldChanged();
    void defaultSortOrderChanged();
    void showDirsFirstChanged();
    void caseSensitiveSortChanged();
    void directorySpecificViewsChanged();
    void vimMotionsChanged();
    void showFreeSpaceChanged();
    void placesIconSizeChanged();
    void iconZoomLevelChanged();
    void sidebarWidthChanged();
    void expandableFoldersChanged();
    void folderItemCountChanged();
    void menuPreferencesChanged();
    void showNetworkSectionChanged();
    void scrollSpeedChanged();
    void detailsColumnWidthsChanged();
    void detailsColumnOrderChanged();
    void iconThemeVersionChanged();

private:
    AppController();

    bool m_showHidden {};
    bool m_opaqueHidden {};
    bool m_confirmPermanentDelete {};
    bool m_restoreTabs {};
    bool m_confirmMoveToTrash {};
    int m_dateFormat {};
    QString m_customDateFormat {};
    bool m_thumbnailsEnabled {};
    int m_thumbnailMaxMb {};
    bool m_showSizeColumn {};
    bool m_showTypeColumn {};
    bool m_showDateColumn {};
    bool m_showPermissionsColumn {};
    bool m_singleClick {};
    bool m_dragToScroll {};
    QString m_defaultStartupDirectory {};
    int m_defaultViewMode {};
    int m_defaultSortField {};
    int m_defaultSortOrder {};
    bool m_showDirsFirst {};
    bool m_caseSensitiveSort {};
    bool m_directorySpecificViews {};
    bool m_vimMotions {};
    bool m_showFreeSpace {};
    int m_placesIconSize {};
    int m_iconZoomLevel {};
    int m_sidebarWidth {};
    bool m_expandableFolders {};
    int m_folderItemCount {};
    bool m_menuShowSecondaryEditor {};
    bool m_menuShowUploadOnline {};
    bool m_menuShowSendTo {};
    bool m_menuShowCompress {};
    bool m_menuShowSymlink {};
    bool m_menuShowTerminal {};
    bool m_menuShowDelete {};
    bool m_showNetworkSection {};
    double m_scrollSpeed {};
    QVariantMap m_detailsColumnWidths;
    QStringList m_detailsColumnOrder;
    // Insertion-ordered so the oldest entry can be dropped: keys and views.
    QStringList m_directoryViewOrder;
    QVariantMap m_directoryViews;
    int m_iconThemeVersion = 0;
};

} // namespace atlas
