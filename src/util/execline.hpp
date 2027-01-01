#pragma once

// Fills the codes of a command line (%f, %F, %u, %d...) with file paths, for
// running it with /bin/sh -c.
//
// The line is read once, left to right, so a path is never read again for
// codes or as shell text: a file named "%F;touch x;.png" or "$(touch x)"
// stays a name. Each path is quoted for where its code stands:
//
//   code %f                    ->  code '/x/a b.png'
//   code "%f"                  ->  code ""'/x/a b.png'""   (the entry's quotes
//                                  are closed and opened around it)
//   sh -c "convert %f out.png" ->  the path is quoted for the inner shell
//                                  too, since that text is run again
//
// One case stays up to the entry: quotes of its own around a code inside
// another shell's text (sh -c "convert '%f' out.png"). $ATLAS_SELECTED_PATHS
// is the safe way to reach paths there.
//
// Based on the approach of AstraSuite/Atlas#114 by LKPJohn2026.

#include <QHash>
#include <QString>
#include <QStringList>

namespace atlas::execline {

// values maps a code letter ('f', 'F', 'u', ...) to its paths: one for
// single codes, any number for lists. %i, %c, %k, %m and %v are dropped;
// every other % is left as it is, so shell syntax such as ${f%.*} and
// ${f%%.*} keeps working; a %% is never the start of a code.
QString expand(const QString& line, const QHash<QChar, QStringList>& values);

// value in single quotes, for a POSIX shell.
QString quote(const QString& value);

} // namespace atlas::execline
