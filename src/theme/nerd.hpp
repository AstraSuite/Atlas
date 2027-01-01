#pragma once

// TTY draws a Nerd Font glyph for each Material symbol, as KiiteShell does.
// The table (assets/nerd_symbols.codepoints) is KiiteShell's, with the symbols
// only Atlas uses added at the end.

#include <QString>
#include <QStringList>

namespace atlas::nerd {

// The Nerd Font glyph for the Material symbol name, or empty.
QString glyph(const QString& name);

// The Nerd face to draw glyphs in, picked as KiiteShell picks it: the Mono
// build of a preferred face (X NF -> X NFM), then any Mono Nerd face, then
// any Nerd face at all. Mono faces keep every glyph one cell wide.
QString pickFace(const QStringList& families, const QStringList& preferred);

} // namespace atlas::nerd
