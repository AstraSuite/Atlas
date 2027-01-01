#pragma once

// FileSystemModel: one pane's listing (a folder, search results, the trash,
// recent files or a remote location) on KCoreDirLister, which also keeps it
// up to date as files change. Expanded folders in the tree view are listed
// by the same lister, so they update live too.

#include <QAbstractListModel>
#include <atomic>
#include <memory>
#include <QHash>
#include <QPointer>
#include <QSet>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <KFileItem>

class KCoreDirLister;
class QFileSystemWatcher;

namespace atlas {

class FileSystemEntry;

class FileSystemModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString path READ path WRITE setPath NOTIFY pathChanged)
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(bool isSearching READ isSearching NOTIFY isSearchingChanged)
    // Off: the search filters the open folder. On: it searches every subfolder too.
    Q_PROPERTY(bool searchSubfolders READ searchSubfolders WRITE setSearchSubfolders NOTIFY searchSubfoldersChanged)
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    Q_PROPERTY(QStringList nameFilters READ nameFilters WRITE setNameFilters NOTIFY nameFiltersChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    Q_PROPERTY(bool showDirsFirst READ showDirsFirst WRITE setShowDirsFirst NOTIFY showDirsFirstChanged)
    Q_PROPERTY(bool caseSensitiveSort READ caseSensitiveSort WRITE setCaseSensitiveSort NOTIFY caseSensitiveSortChanged)
    Q_PROPERTY(int sortField READ sortField WRITE setSortField NOTIFY sortFieldChanged)
    Q_PROPERTY(int sortOrder READ sortOrder WRITE setSortOrder NOTIFY sortOrderChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString directorySizeFormatted READ directorySizeFormatted NOTIFY directorySizeChanged)
    // Why the last listing failed, or empty.
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    enum SortField { SortByName, SortBySize, SortByDate, SortByType, SortByDeleted };
    Q_ENUM(SortField)

    enum Role {
        EntryRole = Qt::UserRole + 1,
        NameRole,
        PathRole,
        IsDirRole,
        SizeRole,
        SizeFormattedRole,
        MimeTypeRole,
        MimeDescriptionRole,
        DateModifiedRole,
        DateModifiedFormattedRole,
        PermissionsRole,
        OwnerRole,
        IsImageRole,
        IsHiddenRole,
        DepthRole,
        ExpandedRole,
    };

    explicit FileSystemModel(QObject* parent = nullptr);
    ~FileSystemModel() override;

    [[nodiscard]] QString path() const { return m_path; }
    void setPath(const QString& path);
    [[nodiscard]] QString filterText() const { return m_filterText; }
    void setFilterText(const QString& text);
    [[nodiscard]] QString searchQuery() const { return m_searchQuery; }
    void setSearchQuery(const QString& query);
    [[nodiscard]] bool isSearching() const { return m_isSearching; }
    [[nodiscard]] bool searchSubfolders() const { return m_searchSubfolders; }
    void setSearchSubfolders(bool on);
    [[nodiscard]] bool isLoading() const { return m_isLoading; }
    [[nodiscard]] QStringList nameFilters() const { return m_nameFilters; }
    void setNameFilters(const QStringList& filters);
    [[nodiscard]] bool showHidden() const { return m_showHidden; }
    void setShowHidden(bool show);
    [[nodiscard]] bool showDirsFirst() const { return m_showDirsFirst; }
    void setShowDirsFirst(bool dirsFirst);
    [[nodiscard]] bool caseSensitiveSort() const { return m_caseSensitiveSort; }
    void setCaseSensitiveSort(bool sensitive);
    [[nodiscard]] int sortField() const { return m_sortField; }
    void setSortField(int field);
    [[nodiscard]] int sortOrder() const { return m_sortOrder; }
    void setSortOrder(int order);
    [[nodiscard]] int count() const { return static_cast<int>(m_rows.size()); }
    [[nodiscard]] QString directorySizeFormatted() const { return m_directorySizeFormatted; }
    [[nodiscard]] QString errorString() const { return m_errorString; }

    Q_INVOKABLE atlas::FileSystemEntry* get(int index) const;
    Q_INVOKABLE int indexOfPath(const QString& path) const;
    Q_INVOKABLE int findFirstIndexByPrefix(const QString& prefix, int startIndex = 0) const;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void toggleExpanded(const QString& path);
    Q_INVOKABLE void collapseAll();
    Q_INVOKABLE bool isExpanded(const QString& path) const;

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void pathChanged();
    void filterTextChanged();
    void searchQueryChanged();
    void isSearchingChanged();
    void searchSubfoldersChanged();
    void isLoadingChanged();
    void nameFiltersChanged();
    void showHiddenChanged();
    void showDirsFirstChanged();
    void caseSensitiveSortChanged();
    void sortFieldChanged();
    void sortOrderChanged();
    void countChanged();
    void directorySizeChanged();
    void errorStringChanged();
    // A row's file changed on disk.
    void fileModified(const QString& path);

private:
    void openListing();
    [[nodiscard]] bool isRecentMode() const;
    void loadRecent();
    void applyRecent(const KFileItemList& items);
    void setLoading(bool loading);
    void setError(const QString& error);
    void clearEntries();
    void onItemsAdded(const QUrl& dirUrl, const KFileItemList& items);
    void onItemsDeleted(const KFileItemList& items);
    void onRefreshItems(const QList<QPair<KFileItem, KFileItem>>& items);
    void onClearDir(const QUrl& dirUrl);
    void removeDir(const QUrl& dirUrl);
    void scheduleRebuild();
    void rebuild();
    [[nodiscard]] QList<FileSystemEntry*> filterAndSort(const QList<FileSystemEntry*>& source) const;
    void appendWithChildren(FileSystemEntry* entry, int depth, QList<FileSystemEntry*>& out) const;
    void syncRows(const QList<FileSystemEntry*>& target);
    void startDirectorySize();
    void countFolders(const QList<FileSystemEntry*>& entries);

    KCoreDirLister* m_lister;
    QUrl m_listUrl;
    QString m_path;
    QString m_filterText;
    QString m_searchQuery;
    bool m_isSearching = false;
    bool m_searchSubfolders = false;
    // True while the listing itself is a subfolder search, not the folder.
    [[nodiscard]] bool isSearchListing() const { return m_isSearching && m_searchSubfolders; }
    bool m_isLoading = false;
    QStringList m_nameFilters;
    bool m_showHidden = false;
    bool m_showDirsFirst = true;
    bool m_caseSensitiveSort = false;
    int m_sortField = SortByName;
    int m_sortOrder = 0;
    QString m_directorySizeFormatted;
    QString m_errorString;

    // Entries per listed folder: the root, then expanded tree folders.
    QHash<QUrl, QList<FileSystemEntry*>> m_dirs;
    QHash<QUrl, FileSystemEntry*> m_byUrl;
    QSet<QString> m_expanded;
    QList<FileSystemEntry*> m_rows;
    bool m_rebuildPending = false;
    // Set to stop the running folder-size walk.
    std::shared_ptr<std::atomic_bool> m_sizeCancel;
    QFileSystemWatcher* m_recentWatcher = nullptr;
    quint64 m_recentGeneration = 0;
    quint64 m_countGeneration = 0;
};

} // namespace atlas
