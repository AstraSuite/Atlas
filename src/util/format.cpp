#include "format.hpp"

#include "qthelpers.hpp"

#include <KFormat>
#include <QReadWriteLock>
#include <atomic>

namespace atlas::format {

namespace {

const QString kDefaultPattern = QStringLiteral("yyyy-MM-dd hh:mm");

std::atomic<int> g_dateFormat { 1 };
std::atomic<bool> g_thumbsEnabled { true };
std::atomic<std::int64_t> g_thumbMaxBytes { 0 };
std::atomic<int> g_folderCountMode { 0 };
QReadWriteLock g_patternLock;
QString g_pattern;

} // namespace

void setDateFormat(int format) {
    g_dateFormat = format;
}

void setCustomDateFormat(const QString& pattern) {
    QWriteLocker lock(&g_patternLock);
    g_pattern = pattern.trimmed().isEmpty() ? kDefaultPattern : pattern;
}

void setThumbnailsEnabled(bool enabled) {
    g_thumbsEnabled = enabled;
}

void setThumbnailMaxBytes(std::int64_t bytes) {
    g_thumbMaxBytes = bytes;
}

void setFolderCountMode(int mode) {
    g_folderCountMode = mode;
}

int folderCountMode() {
    return g_folderCountMode;
}

QString msecs(std::int64_t ms, int format) {
    if (format < 0)
        format = g_dateFormat;
    QString pattern;
    {
        QReadLocker lock(&g_patternLock);
        pattern = g_pattern.isEmpty() ? kDefaultPattern : g_pattern;
    }
    return native::formatDateTime(ms, format, pattern);
}

QString size(std::int64_t bytes) {
    // KB/MB/GB in powers of 1024, with one decimal, as Atlas always showed.
    thread_local const KFormat formatter;
    return formatter.formatByteSize(static_cast<double>(bytes), 1, KFormat::JEDECBinaryDialect);
}

bool shouldThumbnail(bool isImage, bool isVideo, std::int64_t size) {
    if ((!isImage && !isVideo) || !g_thumbsEnabled)
        return false;
    const std::int64_t limit = g_thumbMaxBytes;
    return limit <= 0 || size <= limit;
}

} // namespace atlas::format
