#include "placesmodel.hpp"

#include "util/paths.hpp"
#include "util/settings.hpp"

#include <KBookmark>
#include <KFilePlacesModel>
#include <QTimer>

namespace atlas {

namespace {

// Atlas draws Material Symbols. Names without a hyphen already are one (Atlas
// stores those); freedesktop names are mapped.
QString materialIcon(const QString& icon, bool isDir) {
    const QString fallback = isDir ? QStringLiteral("folder") : QStringLiteral("bookmark");
    if (icon.isEmpty())
        return fallback;
    if (!icon.contains(QLatin1Char('-')))
        return icon;
    const QString n = icon.toLower();
    static const QList<QPair<QStringList, QString>> mapped = {
        { { QStringLiteral("terminal") }, QStringLiteral("terminal") },
        { { QStringLiteral("development"), QStringLiteral("code") }, QStringLiteral("code") },
        { { QStringLiteral("home") }, QStringLiteral("home") },
        { { QStringLiteral("download") }, QStringLiteral("file_download") },
        { { QStringLiteral("desktop") }, QStringLiteral("desktop_windows") },
        { { QStringLiteral("document") }, QStringLiteral("description") },
        { { QStringLiteral("music") }, QStringLiteral("music_note") },
        { { QStringLiteral("picture"), QStringLiteral("image"), QStringLiteral("photo") }, QStringLiteral("image") },
        { { QStringLiteral("video"), QStringLiteral("movie") }, QStringLiteral("video_library") },
        { { QStringLiteral("trash"), QStringLiteral("delete") }, QStringLiteral("delete") },
        { { QStringLiteral("network"), QStringLiteral("remote") }, QStringLiteral("lan") },
        { { QStringLiteral("game") }, QStringLiteral("sports_esports") },
        { { QStringLiteral("star") }, QStringLiteral("star") },
        { { QStringLiteral("favorite"), QStringLiteral("heart") }, QStringLiteral("favorite") },
        { { QStringLiteral("cloud") }, QStringLiteral("cloud") },
        { { QStringLiteral("work"), QStringLiteral("briefcase") }, QStringLiteral("work") },
        { { QStringLiteral("lock") }, QStringLiteral("lock") },
        { { QStringLiteral("tag"), QStringLiteral("label") }, QStringLiteral("sell") },
    };
    for (const auto& [keys, value] : mapped) {
        for (const QString& k : keys) {
            if (n.contains(k))
                return value;
        }
    }
    return fallback;
}

const QString kRecentHiddenKey = QStringLiteral("places/recentHidden");

} // namespace

PlacesModel::PlacesModel()
    : m_places(new KFilePlacesModel(this)) {
    // Atlas used to keep its own hidden list; Recent is the one entry that
    // still needs it.
    const QStringList legacyHidden = settings::value(QStringLiteral("places/hiddenPlaces")).toStringList();
    m_recentHidden = settings::value(kRecentHiddenKey, legacyHidden.contains(paths::recentLocation())).toBool();
    const auto changed = [this] { scheduleRebuild(); };
    connect(m_places, &QAbstractItemModel::rowsInserted, this, changed);
    connect(m_places, &QAbstractItemModel::rowsRemoved, this, changed);
    connect(m_places, &QAbstractItemModel::rowsMoved, this, changed);
    connect(m_places, &QAbstractItemModel::modelReset, this, changed);
    connect(m_places, &QAbstractItemModel::dataChanged, this, changed);
    rebuild();
}

void PlacesModel::scheduleRebuild() {
    if (m_rebuildPending)
        return;
    m_rebuildPending = true;
    QTimer::singleShot(0, this, &PlacesModel::rebuild);
}

// The places Atlas lists, in order: every place and remote bookmark except
// the ones Atlas shows elsewhere, with its own Recent row before the trash.
// Hidden ones are left out unless asked for.
QList<PlacesModel::Row> PlacesModel::collectRows(bool includeHidden) const {
    QList<Row> rows;
    int trashRow = -1;
    for (int i = 0; i < m_places->rowCount(); ++i) {
        const QModelIndex idx = m_places->index(i, 0);
        const auto group = m_places->groupType(idx);
        if (group != KFilePlacesModel::PlacesType && group != KFilePlacesModel::RemoteType)
            continue;
        if (!includeHidden && m_places->isHidden(idx))
            continue;
        // Network mounts and phones are listed with the drives, under Devices.
        if (m_places->isDevice(idx))
            continue;
        const QUrl url = m_places->url(idx);
        // The file system root and remote:/ have their own homes in Atlas.
        if (url.isLocalFile() && (url.toLocalFile() == QLatin1String("/") || url.toLocalFile() == QLatin1String("/root")))
            continue;
        // Atlas shows its own Recent row (read from recently-used.xbel), and
        // recentlyused:/ needs Plasma Activities, which Atlas doesn't.
        if (url.scheme() == QLatin1String("recentlyused") || url.scheme() == QLatin1String("remote"))
            continue;
        // Older Atlas builds bookmarked Recent and the trash folder itself;
        // both duplicate the rows above, so leave them out (but in the file).
        if (url.toString().contains(QLatin1String("recent:///"))
            || (url.isLocalFile() && url.toLocalFile().endsWith(QLatin1String("/.local/share/Trash/files"))))
            continue;
        if (url.scheme() == QLatin1String("trash"))
            trashRow = static_cast<int>(rows.size());
        QString key = url.toString();
        // Two places can share a URL; keep their keys apart.
        while (std::any_of(rows.cbegin(), rows.cend(), [&](const Row& r) { return r.key == key; }))
            key += QLatin1Char('#');
        rows.append({ QPersistentModelIndex(idx), key });
    }
    if (includeHidden || !m_recentHidden) {
        if (trashRow >= 0)
            rows.insert(trashRow, Row {});
        else
            rows.append(Row {});
    }
    return rows;
}

void PlacesModel::rebuild() {
    m_rebuildPending = false;
    const int oldCount = count();
    applyRows(collectRows(false));
    if (count() != oldCount)
        Q_EMIT countChanged();
}

// Turns the current rows into the new ones with row removes, moves and
// inserts instead of a reset, so views can animate what changed.
void PlacesModel::applyRows(const QList<Row>& rows) {
    const auto keyIn = [](const QList<Row>& list, const QString& key, int from = 0) {
        for (int i = from; i < list.size(); ++i) {
            if (list.at(i).key == key)
                return i;
        }
        return -1;
    };
    for (int i = static_cast<int>(m_rows.size()) - 1; i >= 0; --i) {
        if (keyIn(rows, m_rows.at(i).key) < 0) {
            beginRemoveRows({}, i, i);
            m_rows.removeAt(i);
            endRemoveRows();
        }
    }
    for (int i = 0; i < rows.size(); ++i) {
        const int at = keyIn(m_rows, rows.at(i).key, i);
        if (at == i) {
            m_rows[i].source = rows.at(i).source;
        } else if (at > i) {
            beginMoveRows({}, at, at, {}, i);
            m_rows.move(at, i);
            m_rows[i].source = rows.at(i).source;
            endMoveRows();
        } else {
            beginInsertRows({}, i, i);
            m_rows.insert(i, rows.at(i));
            endInsertRows();
        }
    }
    if (!m_rows.isEmpty())
        Q_EMIT dataChanged(index(0), index(static_cast<int>(m_rows.size()) - 1));
}

void PlacesModel::refresh() {
    m_places->refresh();
    rebuild();
}

bool PlacesModel::isRecentRow(int index) const {
    return index >= 0 && index < m_rows.size() && !m_rows.at(index).source.isValid();
}

QModelIndex PlacesModel::sourceFor(const QString& path) const {
    const QUrl url = paths::toUrl(path).adjusted(QUrl::StripTrailingSlash);
    for (int i = 0; i < m_places->rowCount(); ++i) {
        const QModelIndex idx = m_places->index(i, 0);
        if (m_places->url(idx).adjusted(QUrl::StripTrailingSlash) == url)
            return idx;
    }
    return {};
}

void PlacesModel::addBookmark(const QString& path, const QString& name, const QString& icon) {
    if (path.isEmpty() || sourceFor(path).isValid())
        return;
    QString title = name;
    if (title.isEmpty())
        title = paths::fileName(path).isEmpty() ? path : paths::fileName(path);
    m_places->addPlace(title, paths::toUrl(path), icon.isEmpty() ? QStringLiteral("folder") : icon);
}

void PlacesModel::addCustomPlace(const QString& name, const QString& path, const QString& icon) {
    addBookmark(path, name, icon);
}

void PlacesModel::movePlace(int fromIndex, int toIndex) {
    if (fromIndex == toIndex || fromIndex < 0 || toIndex < 0 || fromIndex >= m_rows.size() || toIndex >= m_rows.size())
        return;
    if (isRecentRow(fromIndex))
        return;
    // KFilePlacesModel moves an item before a row; find the source row that
    // should follow it.
    int target = toIndex > fromIndex ? toIndex + 1 : toIndex;
    while (target < m_rows.size() && isRecentRow(target))
        ++target;
    const int sourceFrom = m_rows.at(fromIndex).source.row();
    const int sourceTo = target < m_rows.size() ? m_rows.at(target).source.row() : m_places->rowCount();
    m_places->movePlace(sourceFrom, sourceTo);
}

QVariantList PlacesModel::allPlaces() const {
    QVariantList list;
    for (const Row& row : collectRows(true)) {
        QVariantMap m;
        if (!row.source.isValid()) {
            m[QStringLiteral("name")] = QStringLiteral("Recent");
            m[QStringLiteral("path")] = paths::recentLocation();
            m[QStringLiteral("iconName")] = QStringLiteral("history");
            m[QStringLiteral("isCustom")] = false;
            m[QStringLiteral("hidden")] = m_recentHidden;
            m[QStringLiteral("movable")] = false;
        } else {
            const QModelIndex idx = row.source;
            m[QStringLiteral("name")] = m_places->text(idx);
            m[QStringLiteral("path")] = paths::fromUrl(m_places->url(idx));
            m[QStringLiteral("iconName")] = materialIcon(m_places->data(idx, KFilePlacesModel::IconNameRole).toString(), true);
            m[QStringLiteral("isCustom")] = m_places->bookmarkForIndex(idx).metaDataItem(QStringLiteral("isSystemItem")) != QLatin1String("true");
            m[QStringLiteral("hidden")] = m_places->isHidden(idx);
            m[QStringLiteral("movable")] = true;
        }
        list.append(m);
    }
    return list;
}

void PlacesModel::moveAnyPlace(int fromIndex, int toIndex) {
    const QList<Row> rows = collectRows(true);
    if (fromIndex == toIndex || fromIndex < 0 || toIndex < 0 || fromIndex >= rows.size() || toIndex >= rows.size())
        return;
    if (!rows.at(fromIndex).source.isValid())
        return;
    // KFilePlacesModel moves an item before a row; find the source row that
    // should follow it. Recent has no row of its own, so skip past it.
    int target = toIndex > fromIndex ? toIndex + 1 : toIndex;
    while (target < rows.size() && !rows.at(target).source.isValid())
        ++target;
    const int sourceFrom = rows.at(fromIndex).source.row();
    const int sourceTo = target < rows.size() ? rows.at(target).source.row() : m_places->rowCount();
    m_places->movePlace(sourceFrom, sourceTo);
}

void PlacesModel::removeBookmark(int index) {
    removePlace(index);
}

void PlacesModel::removePlace(int index) {
    if (index < 0 || index >= m_rows.size())
        return;
    if (isRecentRow(index)) {
        m_recentHidden = true;
        settings::set(kRecentHiddenKey, true);
        rebuild();
        return;
    }
    m_places->removePlace(m_rows.at(index).source);
}

void PlacesModel::removeBookmarkByPath(const QString& path) {
    removePlaceByPath(path);
}

void PlacesModel::removePlaceByPath(const QString& path) {
    if (paths::isRecent(path)) {
        hidePlace(path);
        return;
    }
    const QModelIndex idx = sourceFor(path);
    if (idx.isValid())
        m_places->removePlace(idx);
}

void PlacesModel::updatePlace(int index, const QString& name, const QString& iconName) {
    if (index < 0 || index >= m_rows.size() || isRecentRow(index))
        return;
    const QModelIndex idx = m_rows.at(index).source;
    m_places->editPlace(idx, name, m_places->url(idx), iconName);
}

void PlacesModel::updatePlaceByPath(const QString& path, const QString& name, const QString& iconName) {
    const QModelIndex idx = sourceFor(path);
    if (idx.isValid())
        m_places->editPlace(idx, name, m_places->url(idx), iconName);
}

bool PlacesModel::isBookmarked(const QString& path) const {
    return sourceFor(path).isValid();
}

void PlacesModel::toggleBookmark(const QString& path) {
    if (isBookmarked(path))
        removePlaceByPath(path);
    else
        addBookmark(path);
}

void PlacesModel::hidePlace(const QString& path) {
    if (paths::isRecent(path)) {
        m_recentHidden = true;
        settings::set(kRecentHiddenKey, true);
        rebuild();
        return;
    }
    const QModelIndex idx = sourceFor(path);
    if (idx.isValid())
        m_places->setPlaceHidden(idx, true);
}

void PlacesModel::unhidePlace(const QString& path) {
    if (paths::isRecent(path)) {
        m_recentHidden = false;
        settings::set(kRecentHiddenKey, false);
        rebuild();
        return;
    }
    const QModelIndex idx = sourceFor(path);
    if (idx.isValid())
        m_places->setPlaceHidden(idx, false);
}

bool PlacesModel::isPlaceHidden(const QString& path) const {
    if (paths::isRecent(path))
        return m_recentHidden;
    const QModelIndex idx = sourceFor(path);
    return idx.isValid() && m_places->isHidden(idx);
}

int PlacesModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : count();
}

QVariant PlacesModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Row& row = m_rows.at(index.row());
    if (!row.source.isValid()) {
        switch (role) {
        case Qt::DisplayRole:
        case NameRole:
            return QStringLiteral("Recent");
        case PathRole:
            return paths::recentLocation();
        case IconNameRole:
            return QStringLiteral("history");
        case BytesFreeRole:
        case BytesTotalRole:
            return qint64(0);
        case FreeSpaceFormattedRole:
            return QString();
        default:
            return false;
        }
    }
    const QModelIndex idx = row.source;
    const QUrl url = m_places->url(idx);
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return m_places->text(idx);
    case PathRole:
        return paths::fromUrl(url);
    case IconNameRole:
        return materialIcon(m_places->data(idx, KFilePlacesModel::IconNameRole).toString(), true);
    case IsTrashRole:
        return url.scheme() == QLatin1String("trash");
    case IsCustomRole:
        return m_places->bookmarkForIndex(idx).metaDataItem(QStringLiteral("isSystemItem")) != QLatin1String("true");
    case IsNetworkRole:
        return !url.isLocalFile() && url.scheme() != QLatin1String("trash");
    case IsDeviceRole:
    case IsRemovableRole:
        return false;
    case BytesFreeRole:
    case BytesTotalRole:
        return qint64(0);
    case FreeSpaceFormattedRole:
        return QString();
    default:
        return {};
    }
}

QHash<int, QByteArray> PlacesModel::roleNames() const {
    return {
        { NameRole, "name" },
        { PathRole, "path" },
        { IconNameRole, "iconName" },
        { IsDeviceRole, "isDevice" },
        { IsRemovableRole, "isRemovable" },
        { IsTrashRole, "isTrash" },
        { IsCustomRole, "isCustom" },
        { IsNetworkRole, "isNetwork" },
        { BytesFreeRole, "bytesFree" },
        { BytesTotalRole, "bytesTotal" },
        { FreeSpaceFormattedRole, "freeSpaceFormatted" },
    };
}

} // namespace atlas
