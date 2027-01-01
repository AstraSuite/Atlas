#pragma once

// Size, date and folder-count formatting, following the preferences that
// AppController mirrors here so any thread can format.

#include <QString>
#include <cstdint>

namespace atlas::format {

void setDateFormat(int format);
void setCustomDateFormat(const QString& pattern);
void setThumbnailsEnabled(bool enabled);
void setThumbnailMaxBytes(std::int64_t bytes);
void setFolderCountMode(int mode);
int folderCountMode();

// Formats a timestamp per the date preference (or `format` when >= 0).
QString msecs(std::int64_t msecs, int format = -1);
QString size(std::int64_t bytes);
bool shouldThumbnail(bool isImage, bool isVideo, std::int64_t size);

} // namespace atlas::format
