#include "filesystementry.hpp"

#include "util/icons.hpp"

#include "util/format.hpp"

#include <KIO/UDSEntry>

namespace atlas {

FileSystemEntry::FileSystemEntry(const KFileItem& item, const QUrl& dirUrl, QObject* parent)
    : QObject(parent)
    , m_item(item)
    , m_dirUrl(dirUrl) {
    updateDerived();
}

void FileSystemEntry::setItem(const KFileItem& item) {
    m_item = item;
    ++m_revision;
    updateDerived();
    Q_EMIT entryChanged();
}

void FileSystemEntry::updateDerived() {
    const QUrl url = m_item.url();
    bool local = false;
    const QUrl mostLocal = m_item.mostLocalUrl(&local);
    m_localPath = local ? mostLocal.toLocalFile() : QString();
    // Trashed files keep their trash:/ URL, which is what KIO restores and
    // deletes by; everything else on disk goes by its plain path.
    if (url.scheme() == QLatin1String("trash"))
        m_path = url.toString();
    else
        m_path = local ? m_localPath : url.toString();
    m_mimeType = m_item.mimetype();
}

QString FileSystemEntry::formattedSize() const {
    if (m_item.isDir())
        return m_folderCount;
    return format::size(static_cast<qint64>(m_item.size()));
}

void FileSystemEntry::setFolderCount(const QString& text) {
    if (m_folderCount == text)
        return;
    m_folderCount = text;
    Q_EMIT entryChanged();
}

QString FileSystemEntry::formattedDate() const {
    const QDateTime time = lastModified();
    return time.isValid() ? format::msecs(time.toMSecsSinceEpoch()) : QString();
}

QString FileSystemEntry::permissions() const {
    const mode_t mode = m_item.permissions();
    static constexpr mode_t bits[] = { 0400, 0200, 0100, 040, 020, 010, 04, 02, 01 };
    static constexpr char chars[] = "rwxrwxrwx";
    QString out(9, QLatin1Char('-'));
    for (int i = 0; i < 9; ++i) {
        if (mode & bits[i])
            out[i] = QLatin1Char(chars[i]);
    }
    return out;
}

QString FileSystemEntry::suffix() const {
    const QString n = m_item.name();
    const qsizetype dot = n.lastIndexOf(QLatin1Char('.'));
    return dot > 0 ? n.mid(dot + 1) : QString();
}

bool FileSystemEntry::isText() const {
    return m_mimeType.startsWith(QLatin1String("text/")) || m_mimeType.contains(QLatin1String("json"))
        || m_mimeType.contains(QLatin1String("xml"));
}

bool FileSystemEntry::hasThumbnail() const {
    if (m_localPath.isEmpty())
        return false;
    // Documents KIO can render a first page of go with images.
    const bool page = m_mimeType == QLatin1String("application/pdf") || m_mimeType == QLatin1String("application/postscript");
    return format::shouldThumbnail(isImage() || page, isVideo(), size());
}

bool FileSystemEntry::isTrashItem() const {
    return m_item.url().scheme() == QLatin1String("trash");
}

QString FileSystemEntry::originalPath() const {
    if (isTrashItem())
        return m_item.entry().stringValue(KIO::UDSEntry::UDS_EXTRA);
    return m_item.url().adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash).path();
}

QDateTime FileSystemEntry::deletionDate() const {
    if (!isTrashItem())
        return {};
    return QDateTime::fromString(m_item.entry().stringValue(KIO::UDSEntry::UDS_EXTRA + 1), Qt::ISODate);
}

QString FileSystemEntry::deletionTime() const {
    const QDateTime date = deletionDate();
    return date.isValid() ? format::msecs(date.toMSecsSinceEpoch()) : QString();
}

void FileSystemEntry::setTreeState(int depth, bool expanded) {
    if (m_depth == depth && m_expanded == expanded)
        return;
    m_depth = depth;
    m_expanded = expanded;
    Q_EMIT treeChanged();
}

QString FileSystemEntry::iconSource() const {
    return icons::forItem(m_item);
}

} // namespace atlas
