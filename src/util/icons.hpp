#pragma once

// image://icon URLs for theme icons, with the fallbacks Atlas uses.

#include <QString>

class KFileItem;

namespace atlas::icons {

QString forName(const QString& name, const QString& fallback = {});
QString forFile(const QString& name, bool isDir, const QString& mimeType);
// An entry's icon. Folders follow caelestia-shell's file dialog: its table of
// known places (XDG user folders where they really are, MEGA, Steam...) as
// folder-<name>, then .git/.github; any other folder may name its icon in a
// freedesktop .directory file (through KFileItem).
QString forItem(const KFileItem& item);
// A Material Symbols glyph name for a MIME type, for path suggestions.
QString glyphForMime(const QString& mime);

} // namespace atlas::icons
