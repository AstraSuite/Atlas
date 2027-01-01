#pragma once

// DriveManager: the sidebar's drives, from Solid (UDisks2). Mounts,
// unmounts and ejects through Solid too, and updates as devices come, go,
// mount and unmount.

#include "util/singleton.hpp"

#include <QAbstractListModel>
#include <QStringList>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class DriveManager : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(DriveManager)

    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool showHiddenDevices READ showHiddenDevices WRITE setShowHiddenDevices NOTIFY showHiddenDevicesChanged)

public:
    enum Role {
        NameRole = Qt::UserRole + 1,
        DevicePathRole,
        MountPointRole,
        SizeFormattedRole,
        FsTypeRole,
        ModelRole,
        IsMountedRole,
        IsRemovableRole,
        BytesFreeRole,
        BytesTotalRole,
        FreeSpaceFormattedRole,
        IsHiddenRole,
    };

    [[nodiscard]] int count() const { return static_cast<int>(m_visible.size()); }
    [[nodiscard]] bool showHiddenDevices() const { return m_showHiddenDevices; }
    void setShowHiddenDevices(bool show);

    Q_INVOKABLE void refresh();
    // tabIndex: where deviceMounted asks to open it (-1 for a new tab).
    Q_INVOKABLE void mountDevice(const QString& devicePath, int tabIndex = 0);
    Q_INVOKABLE void unmountDevice(const QString& devicePath);
    Q_INVOKABLE void ejectDevice(const QString& devicePath);
    Q_INVOKABLE void hideDevice(const QString& devicePath);
    Q_INVOKABLE void unhideDevice(const QString& devicePath);
    Q_INVOKABLE void toggleDeviceHidden(const QString& devicePath);
    Q_INVOKABLE bool isDeviceHidden(const QString& devicePath, const QString& name = {}) const;
    Q_INVOKABLE QStringList hiddenDevices() const { return m_hidden; }
    Q_INVOKABLE void setHiddenDevices(const QStringList& list);
    Q_INVOKABLE QVariantList allDevices() const;

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();
    void showHiddenDevicesChanged();
    void deviceMounted(const QString& mountPoint, int tabIndex);
    void deviceUnmounted(const QString& devicePath);
    void operationFailed(const QString& error);

private:
    struct Drive {
        QString udi;
        QString name;
        QString devicePath;
        QString mountPoint;
        QString sizeFormatted;
        QString fsType;
        QString model;
        // Survives /dev/sdX names swapping between boots.
        QString stableId;
        bool isMounted = false;
        bool isRemovable = false;
        bool isOptical = false;
        qint64 bytesFree = 0;
        qint64 bytesTotal = 0;
        [[nodiscard]] QString freeSpaceFormatted() const;
    };

    DriveManager();
    void scan();
    void applyFilters();
    void saveHidden() const;
    [[nodiscard]] QString hideKeyFor(const QString& devicePath) const;
    [[nodiscard]] const Drive* find(const QString& devicePath) const;
    void watchAccess(const QString& udi);

    QList<Drive> m_all;
    QList<Drive> m_visible;
    QStringList m_hidden;
    bool m_showHiddenDevices = false;
    QTimer m_refreshTimer;
};

} // namespace atlas
