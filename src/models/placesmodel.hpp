#pragma once

// PlacesModel: the sidebar's places, from KFilePlacesModel (the same
// user-places.xbel Dolphin and the KDE file dialogs use), plus Atlas's
// Recent entry. Devices come from DriveManager.

#include "util/singleton.hpp"

#include <QAbstractListModel>
#include <QPersistentModelIndex>
#include <QSet>
#include <QtQmlIntegration/qqmlintegration.h>

class KFilePlacesModel;

namespace atlas {

class PlacesModel : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(PlacesModel)

    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        PathRole,
        IconNameRole,
        IsDeviceRole,
        IsRemovableRole,
        IsTrashRole,
        IsCustomRole,
        IsNetworkRole,
        BytesFreeRole,
        BytesTotalRole,
        FreeSpaceFormattedRole,
    };

    [[nodiscard]] int count() const { return static_cast<int>(m_rows.size()); }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void addBookmark(const QString& path, const QString& name = {}, const QString& icon = {});
    Q_INVOKABLE void addCustomPlace(const QString& name, const QString& path, const QString& icon = QStringLiteral("folder"));
    Q_INVOKABLE void movePlace(int fromIndex, int toIndex);
    Q_INVOKABLE void removeBookmark(int index);
    Q_INVOKABLE void removePlace(int index);
    Q_INVOKABLE void removeBookmarkByPath(const QString& path);
    Q_INVOKABLE void removePlaceByPath(const QString& path);
    Q_INVOKABLE void updatePlace(int index, const QString& name, const QString& iconName);
    // Works for hidden places too, which have no row.
    Q_INVOKABLE void updatePlaceByPath(const QString& path, const QString& name, const QString& iconName);
    Q_INVOKABLE bool isBookmarked(const QString& path) const;
    Q_INVOKABLE void toggleBookmark(const QString& path);
    Q_INVOKABLE void hidePlace(const QString& path);
    Q_INVOKABLE void unhidePlace(const QString& path);
    Q_INVOKABLE bool isPlaceHidden(const QString& path) const;
    // Every place, hidden ones too, for the editor in Preferences: name,
    // path, iconName, isCustom, hidden and movable.
    Q_INVOKABLE QVariantList allPlaces() const;
    // Moves a place by its position in allPlaces().
    Q_INVOKABLE void moveAnyPlace(int fromIndex, int toIndex);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();

private:
    // A KFilePlacesModel row, or Atlas's Recent entry when source is invalid.
    struct Row {
        QPersistentModelIndex source;
        // Stays valid after the source row is gone, to match rows across a
        // rebuild: the place's URL, or empty for Recent.
        QString key;
    };

    PlacesModel();
    void rebuild();
    [[nodiscard]] QList<Row> collectRows(bool includeHidden) const;
    void applyRows(const QList<Row>& rows);
    void scheduleRebuild();
    [[nodiscard]] QModelIndex sourceFor(const QString& path) const;
    [[nodiscard]] bool isRecentRow(int index) const;

    KFilePlacesModel* m_places;
    QList<Row> m_rows;
    bool m_recentHidden = false;
    bool m_rebuildPending = false;
};

} // namespace atlas
