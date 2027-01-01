#pragma once

// image://icon URLs for theme icons, with the fallbacks Atlas uses.

#include <QString>

class KFileItem;

namespace atlas::icons {

QString forName(const QString& name, const QString& fallback = {});
QString forFile(const QString& name, bool isDir, const QString& mimeType);
// An entry's icon, by the freedesktop convention: a folder's .directory
// Icon= first, then the XDG user folders where they really are (both from
// KFileItem), then caelestia-shell's table of well-known folders.
QString forItem(const KFileItem& item);
// A Material Symbols glyph name for a MIME type, for path suggestions.
QString glyphForMime(const QString& mime);

} // namespace atlas::icons
