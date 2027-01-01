#include "drivemanager.hpp"

#include "util/format.hpp"
#include "util/settings.hpp"

#include <QFileInfo>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <QStorageInfo>
#include <Solid/Block>
#include <Solid/Device>
#include <Solid/DeviceNotifier>
#include <Solid/NetworkShare>
#include <Solid/OpticalDrive>
#include <Solid/PortableMediaPlayer>
#include <Solid/StorageAccess>
#include <Solid/StorageDrive>
#include <Solid/StorageVolume>

namespace atlas {

namespace {

const QString kHiddenKey = QStringLiteral("devices/hiddenDevices");

Solid::Device driveOf(Solid::Device device) {
    while (device.isValid() && !device.is<Solid::StorageDrive>())
        device = device.parent();
    return device;
}

} // namespace

QString DriveManager::Drive::freeSpaceFormatted() const {
    if (bytesTotal > 0)
        return QStringLiteral("%1 free of %2").arg(format::size(bytesFree), format::size(bytesTotal));
    return sizeFormatted;
}

DriveManager::DriveManager()
    : m_hidden(settings::value(kHiddenKey).toStringList()) {
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(150);
    connect(&m_refreshTimer, &QTimer::timeout, this, &DriveManager::scan);
    auto* notifier = Solid::DeviceNotifier::instance();
    connect(notifier, &Solid::DeviceNotifier::deviceAdded, this, [this](const QString& udi) {
        watchAccess(udi);
        refresh();
    });
    connect(notifier, &Solid::DeviceNotifier::deviceRemoved, this, &DriveManager::refresh);
    scan();
}

void DriveManager::watchAccess(const QString& udi) {
    Solid::Device device(udi);
    if (auto* access = device.as<Solid::StorageAccess>())
        connect(access, &Solid::StorageAccess::accessibilityChanged, this, &DriveManager::refresh, Qt::UniqueConnection);
}

void DriveManager::refresh() {
    m_refreshTimer.start();
}

void DriveManager::scan() {
    QList<Drive> found;
    const auto devices = Solid::Device::listFromType(Solid::DeviceInterface::StorageVolume);
    for (const Solid::Device& device : devices) {
        const auto* volume = device.as<Solid::StorageVolume>();
        const auto* access = device.as<Solid::StorageAccess>();
        const auto* block = device.as<Solid::Block>();
        if (!volume || !access || !block || volume->usage() != Solid::StorageVolume::FileSystem)
            continue;
        if (volume->fsType() == QLatin1String("swap"))
            continue;
        watchAccess(device.udi());
        const Solid::Device driveDevice = driveOf(device);
        const auto* drive = driveDevice.as<Solid::StorageDrive>();
        Drive d;
        d.udi = device.udi();
        d.devicePath = block->device();
        d.fsType = volume->fsType();
        d.model = driveDevice.isValid() ? driveDevice.product().trimmed() : QString();
        d.name = !volume->label().isEmpty() ? volume->label() : (!d.model.isEmpty() ? d.model : QFileInfo(d.devicePath).fileName());
        d.sizeFormatted = volume->size() > 0 ? format::size(static_cast<qint64>(volume->size())) : QString();
        if (!volume->uuid().isEmpty())
            d.stableId = QStringLiteral("uuid:") + volume->uuid();
        d.isMounted = access->isAccessible();
        d.mountPoint = d.isMounted ? access->filePath() : QString();
        d.isRemovable = drive && (drive->isRemovable() || drive->isHotpluggable());
        d.isOptical = driveDevice.is<Solid::OpticalDrive>();
        // Loop devices only matter while something has them mounted.
        if (d.devicePath.startsWith(QLatin1String("/dev/loop")) && !d.isMounted)
            continue;
        if (d.isMounted) {
            const QStorageInfo storage(d.mountPoint);
            if (storage.isValid()) {
                d.bytesFree = storage.bytesAvailable();
                d.bytesTotal = storage.bytesTotal();
            }
        }
        found.append(d);
    }
    std::sort(found.begin(), found.end(), [](const Drive& a, const Drive& b) { return a.devicePath < b.devicePath; });
    // After the disks: network mounts, then phones.
    scanNetworkShares(found);
    scanPhones(found);
    m_all = found;

    // Settings written before stable ids stored /dev paths; move each to the
    // id of the device at that path now.
    QStringList migrated;
    for (const QString& entry : std::as_const(m_hidden)) {
        const QString key = entry.startsWith(QLatin1String("/dev/")) ? hideKeyFor(entry) : entry;
        if (!migrated.contains(key))
            migrated.append(key);
    }
    if (migrated != m_hidden) {
        m_hidden = migrated;
        saveHidden();
    }
    applyFilters();
}

void DriveManager::scanNetworkShares(QList<Drive>& found) {
    QList<Drive> shares;
    // Solid lists NFS, SMB/CIFS and FUSE mounts such as sshfs and rclone,
    // mounted or set up in fstab.
    const auto devices = Solid::Device::listFromType(Solid::DeviceInterface::NetworkShare);
    for (const Solid::Device& device : devices) {
        const auto* share = device.as<Solid::NetworkShare>();
        const auto* access = device.as<Solid::StorageAccess>();
        if (!share || !access)
            continue;
        watchAccess(device.udi());
        Drive d;
        d.kind = QStringLiteral("network");
        d.udi = device.udi();
        // No block device: the udi stands in for it.
        d.devicePath = device.udi();
        d.isMounted = access->isAccessible();
        d.mountPoint = d.isMounted ? access->filePath() : QString();
        const QUrl url = share->url();
        // The fstab backend's product is the mount point, set or not.
        const QString mountPath = d.isMounted ? d.mountPoint : device.product();
        d.stableId = QStringLiteral("share:") + mountPath;
        d.model = url.isValid() ? url.toDisplayString() : QString();
        switch (share->type()) {
        case Solid::NetworkShare::Nfs:
            d.fsType = QStringLiteral("nfs");
            break;
        case Solid::NetworkShare::Cifs:
        case Solid::NetworkShare::Smb3:
            d.fsType = QStringLiteral("smb");
            break;
        default:
            d.fsType = url.scheme();
            break;
        }
        if (d.isMounted) {
            const QStorageInfo storage(d.mountPoint);
            if (storage.isValid()) {
                d.fsType = QString::fromLatin1(storage.fileSystemType());
                d.bytesFree = storage.bytesAvailable();
                d.bytesTotal = storage.bytesTotal();
                // What was mounted: "me@host:/path", "host:/export", "//host/share".
                d.model = QString::fromLocal8Bit(storage.device());
            }
        }
        d.name = !d.model.isEmpty() ? d.model : QFileInfo(mountPath).fileName();
        shares.append(d);
    }
    std::sort(shares.begin(), shares.end(), [](const Drive& a, const Drive& b) { return QString::localeAwareCompare(a.name, b.name) < 0; });
    found += shares;
}

void DriveManager::scanPhones(QList<Drive>& found) {
    QList<Drive> phones;
    // Phones and cameras that speak MTP, browsed through kio-extras' mtp
    // worker the way Dolphin does; nothing is mounted.
    const auto devices = Solid::Device::listFromType(Solid::DeviceInterface::PortableMediaPlayer);
    for (const Solid::Device& device : devices) {
        const auto* player = device.as<Solid::PortableMediaPlayer>();
        if (!player || !player->supportedProtocols().contains(QLatin1String("mtp")))
            continue;
        Drive d;
        d.kind = QStringLiteral("phone");
        d.udi = device.udi();
        d.devicePath = device.udi();
        d.fsType = QStringLiteral("mtp");
        d.model = QStringLiteral("%1 %2").arg(device.vendor(), device.product()).trimmed();
        d.name = !device.description().isEmpty() ? device.description() : d.model;
        d.stableId = QStringLiteral("mtp:") + (d.model.isEmpty() ? device.udi() : d.model);
        d.isMounted = true;
        d.isRemovable = true;
        d.mountPoint = QStringLiteral("mtp:udi=") + device.udi();
        phones.append(d);
    }
    std::sort(phones.begin(), phones.end(), [](const Drive& a, const Drive& b) { return QString::localeAwareCompare(a.name, b.name) < 0; });
    found += phones;
}

// Updates the visible rows with row removes, moves and inserts instead of a
// reset, so the sidebar can animate drives appearing and going away.
void DriveManager::applyFilters() {
    const int oldCount = count();
    QList<Drive> next;
    for (const Drive& d : std::as_const(m_all)) {
        if (m_showHiddenDevices || !isDeviceHidden(d.devicePath, d.name))
            next.append(d);
    }
    const auto udiIn = [](const QList<Drive>& list, const QString& udi, int from = 0) {
        for (int i = from; i < list.size(); ++i) {
            if (list.at(i).udi == udi)
                return i;
        }
        return -1;
    };
    for (int i = static_cast<int>(m_visible.size()) - 1; i >= 0; --i) {
        if (udiIn(next, m_visible.at(i).udi) < 0) {
            beginRemoveRows({}, i, i);
            m_visible.removeAt(i);
            endRemoveRows();
        }
    }
    for (int i = 0; i < next.size(); ++i) {
        const int at = udiIn(m_visible, next.at(i).udi, i);
        if (at == i) {
            m_visible[i] = next.at(i);
        } else if (at > i) {
            beginMoveRows({}, at, at, {}, i);
            m_visible.move(at, i);
            m_visible[i] = next.at(i);
            endMoveRows();
        } else {
            beginInsertRows({}, i, i);
            m_visible.insert(i, next.at(i));
            endInsertRows();
        }
    }
    if (!m_visible.isEmpty())
        Q_EMIT dataChanged(index(0), index(static_cast<int>(m_visible.size()) - 1));
    if (count() != oldCount)
        Q_EMIT countChanged();
}

void DriveManager::setShowHiddenDevices(bool show) {
    if (m_showHiddenDevices == show)
        return;
    m_showHiddenDevices = show;
    applyFilters();
    Q_EMIT showHiddenDevicesChanged();
}

const DriveManager::Drive* DriveManager::find(const QString& devicePath) const {
    for (const Drive& d : m_all) {
        if (d.devicePath == devicePath)
            return &d;
    }
    return nullptr;
}

QString DriveManager::hideKeyFor(const QString& devicePath) const {
    const Drive* d = find(devicePath);
    return d && !d->stableId.isEmpty() ? d->stableId : devicePath;
}

bool DriveManager::isDeviceHidden(const QString& devicePath, const QString& name) const {
    const QString key = hideKeyFor(devicePath);
    return m_hidden.contains(key) || (!name.isEmpty() && m_hidden.contains(name));
}

void DriveManager::saveHidden() const {
    settings::set(kHiddenKey, m_hidden);
}

void DriveManager::hideDevice(const QString& devicePath) {
    const QString key = hideKeyFor(devicePath);
    if (key.isEmpty() || m_hidden.contains(key))
        return;
    m_hidden.append(key);
    saveHidden();
    applyFilters();
}

void DriveManager::unhideDevice(const QString& devicePath) {
    const QString key = hideKeyFor(devicePath);
    // Older settings stored the /dev path, so drop that as well.
    const qsizetype removed = m_hidden.removeAll(key) + m_hidden.removeAll(devicePath);
    if (removed == 0)
        return;
    saveHidden();
    applyFilters();
}

void DriveManager::toggleDeviceHidden(const QString& devicePath) {
    if (isDeviceHidden(devicePath))
        unhideDevice(devicePath);
    else
        hideDevice(devicePath);
}

void DriveManager::setHiddenDevices(const QStringList& list) {
    m_hidden = list;
    saveHidden();
    applyFilters();
}

QVariantList DriveManager::allDevices() const {
    QVariantList list;
    for (const Drive& d : m_all) {
        list.append(QVariantMap {
            { QStringLiteral("name"), d.name },
            { QStringLiteral("devicePath"), d.devicePath },
            { QStringLiteral("mountPoint"), d.mountPoint },
            { QStringLiteral("sizeFormatted"), d.sizeFormatted },
            { QStringLiteral("fsType"), d.fsType },
            { QStringLiteral("model"), d.model },
            { QStringLiteral("isMounted"), d.isMounted },
            { QStringLiteral("isRemovable"), d.isRemovable },
            { QStringLiteral("freeSpaceFormatted"), d.freeSpaceFormatted() },
            { QStringLiteral("isHidden"), isDeviceHidden(d.devicePath, d.name) },
            { QStringLiteral("kind"), d.kind },
        });
    }
    return list;
}

void DriveManager::mountDevice(const QString& devicePath, int tabIndex) {
    const Drive* d = find(devicePath);
    if (!d)
        return;
    if (d->isMounted && !d->mountPoint.isEmpty()) {
        Q_EMIT deviceMounted(d->mountPoint, tabIndex);
        return;
    }
    Solid::Device device(d->udi);
    auto* access = device.as<Solid::StorageAccess>();
    if (!access)
        return;
    connect(
        access, &Solid::StorageAccess::setupDone, this,
        [this, tabIndex, udi = d->udi](Solid::ErrorType error, const QVariant& errorData, const QString&) {
            refresh();
            if (error != Solid::NoError) {
                Q_EMIT operationFailed(errorData.toString().isEmpty() ? QStringLiteral("Could not mount the device") : errorData.toString());
                return;
            }
            Solid::Device mounted(udi);
            if (auto* a = mounted.as<Solid::StorageAccess>(); a && !a->filePath().isEmpty())
                Q_EMIT deviceMounted(a->filePath(), tabIndex);
        },
        Qt::SingleShotConnection);
    access->setup();
}

void DriveManager::unmountDevice(const QString& devicePath) {
    const Drive* d = find(devicePath);
    if (!d || d->kind == QLatin1String("phone"))
        return;
    if (d->kind == QLatin1String("network") && d->fsType.startsWith(QLatin1String("fuse"))) {
        // A FUSE mount belongs to the user who made it: fusermount undoes it
        // without root, where Solid's umount would need it.
        auto* proc = new QProcess(this);
        proc->setProcessChannelMode(QProcess::MergedChannels);
        connect(proc, &QProcess::finished, this, [this, proc, devicePath](int code, QProcess::ExitStatus status) {
            proc->deleteLater();
            refresh();
            if (status != QProcess::NormalExit || code != 0) {
                const QString out = QString::fromLocal8Bit(proc->readAll()).trimmed();
                Q_EMIT operationFailed(out.isEmpty() ? QStringLiteral("Could not unmount the share") : out);
                return;
            }
            Q_EMIT deviceUnmounted(devicePath);
        });
        proc->start(QStandardPaths::findExecutable(QStringLiteral("fusermount3")).isEmpty() ? QStringLiteral("fusermount") : QStringLiteral("fusermount3"),
            { QStringLiteral("-u"), d->mountPoint });
        return;
    }
    Solid::Device device(d->udi);
    auto* access = device.as<Solid::StorageAccess>();
    if (!access)
        return;
    connect(
        access, &Solid::StorageAccess::teardownDone, this,
        [this, devicePath](Solid::ErrorType error, const QVariant& errorData, const QString&) {
            refresh();
            if (error != Solid::NoError) {
                Q_EMIT operationFailed(errorData.toString().isEmpty() ? QStringLiteral("Could not unmount the device") : errorData.toString());
                return;
            }
            Q_EMIT deviceUnmounted(devicePath);
        },
        Qt::SingleShotConnection);
    access->teardown();
}

void DriveManager::ejectDevice(const QString& devicePath) {
    const Drive* d = find(devicePath);
    if (!d)
        return;
    // Only disks have power to cut.
    if (d->kind != QLatin1String("disk")) {
        unmountDevice(devicePath);
        return;
    }
    const Solid::Device driveDevice = driveOf(Solid::Device(d->udi));
    const bool optical = d->isOptical;
    const auto powerOff = [this, devicePath, optical, driveUdi = driveDevice.udi()] {
        Solid::Device drive(driveUdi);
        if (optical) {
            if (auto* opticalDrive = drive.as<Solid::OpticalDrive>())
                opticalDrive->eject();
        } else {
            // Solid has no power-off; UDisks does.
            QProcess::startDetached(QStringLiteral("udisksctl"), { QStringLiteral("power-off"), QStringLiteral("-b"), devicePath });
        }
        refresh();
        Q_EMIT deviceUnmounted(devicePath);
    };
    if (!d->isMounted) {
        powerOff();
        return;
    }
    Solid::Device device(d->udi);
    auto* access = device.as<Solid::StorageAccess>();
    if (!access)
        return;
    connect(
        access, &Solid::StorageAccess::teardownDone, this,
        [this, powerOff](Solid::ErrorType error, const QVariant& errorData, const QString&) {
            if (error != Solid::NoError) {
                refresh();
                Q_EMIT operationFailed(errorData.toString().isEmpty() ? QStringLiteral("Could not unmount the device") : errorData.toString());
                return;
            }
            powerOff();
        },
        Qt::SingleShotConnection);
    access->teardown();
}

int DriveManager::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : count();
}

QVariant DriveManager::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_visible.size())
        return {};
    const Drive& d = m_visible.at(index.row());
    switch (role) {
    case Qt::DisplayRole:
    case NameRole:
        return d.name;
    case DevicePathRole:
        return d.devicePath;
    case MountPointRole:
        return d.mountPoint;
    case SizeFormattedRole:
        return d.sizeFormatted;
    case FsTypeRole:
        return d.fsType;
    case ModelRole:
        return d.model;
    case IsMountedRole:
        return d.isMounted;
    case IsRemovableRole:
        return d.isRemovable;
    case BytesFreeRole:
        return d.bytesFree;
    case BytesTotalRole:
        return d.bytesTotal;
    case FreeSpaceFormattedRole:
        return d.freeSpaceFormatted();
    case IsHiddenRole:
        return isDeviceHidden(d.devicePath, d.name);
    case KindRole:
        return d.kind;
    case CanEjectRole:
        return d.kind == QLatin1String("disk");
    default:
        return {};
    }
}

QHash<int, QByteArray> DriveManager::roleNames() const {
    return {
        { NameRole, "name" },
        { DevicePathRole, "devicePath" },
        { MountPointRole, "mountPoint" },
        { SizeFormattedRole, "sizeFormatted" },
        { FsTypeRole, "fsType" },
        { ModelRole, "model" },
        { IsMountedRole, "isMounted" },
        { IsRemovableRole, "isRemovable" },
        { BytesFreeRole, "bytesFree" },
        { BytesTotalRole, "bytesTotal" },
        { FreeSpaceFormattedRole, "freeSpaceFormatted" },
        { IsHiddenRole, "isHidden" },
        { KindRole, "kind" },
        { CanEjectRole, "canEject" },
    };
}

} // namespace atlas
