#include "execline.hpp"

namespace atlas::execline {

QString quote(const QString& value) {
    QString escaped = value;
    escaped.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return QLatin1Char('\'') + escaped + QLatin1Char('\'');
}

namespace {

QString quoteAll(const QStringList& values) {
    QStringList quoted;
    quoted.reserve(values.size());
    for (const QString& v : values)
        quoted.append(quote(v));
    return quoted.join(QLatin1Char(' '));
}

// text made safe inside double quotes: \ $ ` and " lose their meaning.
QString escapeForDoubleQuotes(const QString& text) {
    QString out;
    out.reserve(text.size());
    for (const QChar c : text) {
        if (c == QLatin1Char('\\') || c == QLatin1Char('$') || c == QLatin1Char('`') || c == QLatin1Char('"'))
            out += QLatin1Char('\\');
        out += c;
    }
    return out;
}

enum class Quote { None, Single, Double };

} // namespace

QString expand(const QString& line, const QHash<QChar, QStringList>& values) {
    QString out;
    out.reserve(line.size() * 2);
    Quote state = Quote::None;
    // Whether the quoted text being read is another shell's script: the
    // argument right after -c.
    bool nested = false;
    // The unquoted word being read, and the one before it, to spot "-c".
    QString word;
    QString lastWord;

    const auto insert = [&](const QStringList& paths) {
        if (paths.isEmpty())
            return;
        const QString words = quoteAll(paths);
        switch (state) {
        case Quote::None:
            out += words;
            word += QLatin1Char('%');
            break;
        case Quote::Single:
            // Close the entry's quotes, add the path, open them again; in a
            // nested script the inner shell gets the path quoted as well.
            out += QLatin1Char('\'') + (nested ? quote(words) : words) + QLatin1Char('\'');
            break;
        case Quote::Double:
            if (nested)
                out += escapeForDoubleQuotes(words);
            else
                out += QLatin1Char('"') + words + QLatin1Char('"');
            break;
        }
    };

    for (qsizetype i = 0; i < line.size(); ++i) {
        const QChar c = line.at(i);
        if (c == QLatin1Char('%') && i + 1 < line.size()) {
            const QChar code = line.at(i + 1);
            // The shell's ${f%%pattern}: both signs stay, and neither starts a code.
            if (code == QLatin1Char('%')) {
                out += QStringLiteral("%%");
                if (state == Quote::None)
                    word += QStringLiteral("%%");
                ++i;
                continue;
            }
            if (values.contains(code)) {
                insert(values.value(code));
                ++i;
                continue;
            }
            // Desktop-entry codes Atlas has nothing for.
            if (QStringView(u"ickmv").contains(code)) {
                ++i;
                continue;
            }
        }
        out += c;
        switch (state) {
        case Quote::None:
            if (c == QLatin1Char('\\') && i + 1 < line.size()) {
                out += line.at(++i);
                word += QLatin1Char('\\');
            } else if (c == QLatin1Char('\'') || c == QLatin1Char('"')) {
                state = c == QLatin1Char('\'') ? Quote::Single : Quote::Double;
                nested = word.isEmpty() && lastWord == QLatin1String("-c");
                // A quoted part makes the word something other than "-c".
                word += c;
            } else if (c.isSpace()) {
                if (!word.isEmpty()) {
                    lastWord = word;
                    word.clear();
                }
            } else {
                word += c;
            }
            break;
        case Quote::Single:
            if (c == QLatin1Char('\''))
                state = Quote::None;
            break;
        case Quote::Double:
            if (c == QLatin1Char('\\') && i + 1 < line.size())
                out += line.at(++i);
            else if (c == QLatin1Char('"'))
                state = Quote::None;
            break;
        }
    }
    return out;
}

} // namespace atlas::execline
