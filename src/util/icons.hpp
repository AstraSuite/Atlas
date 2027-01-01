#pragma once

// image://icon URLs for theme icons, with the fallbacks Atlas uses.

#include <QString>

namespace atlas::icons {

QString forName(const QString& name, const QString& fallback = {});
QString forFile(const QString& name, bool isDir, const QString& mimeType);
// A Material Symbols glyph name for a MIME type, for path suggestions.
QString glyphForMime(const QString& mime);

} // namespace atlas::icons
