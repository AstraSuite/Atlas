#include "nerd.hpp"

#include <QFile>
#include <QHash>

namespace atlas::nerd {

namespace {

const QHash<QString, QString>& table() {
    static const QHash<QString, QString> map = [] {
        QHash<QString, QString> m;
        QFile file(QStringLiteral(":/qt/qml/atlas/assets/nerd_symbols.codepoints"));
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            return m;
        while (!file.atEnd()) {
            const QList<QByteArray> parts = file.readLine().trimmed().split(' ');
            if (parts.size() < 2)
                continue;
            bool ok = false;
            const uint code = parts.at(1).toUInt(&ok, 16);
            if (ok)
                m.insert(QString::fromLatin1(parts.at(0)), QString::fromUcs4(reinterpret_cast<const char32_t*>(&code), 1));
        }
        return m;
    }();
    return map;
}

} // namespace

QString glyph(const QString& name) {
    return table().value(name);
}

QString pickFace(const QStringList& families, const QStringList& preferred) {
    const auto known = [&families](const QString& n) { return families.contains(n); };
    for (const QString& p : preferred) {
        if (p.isEmpty())
            continue;
        QString mono;
        if (p.endsWith(QLatin1String(" NF")))
            mono = p.chopped(3) + QStringLiteral(" NFM");
        else if (p.endsWith(QLatin1String(" Nerd Font")))
            mono = p.chopped(10) + QStringLiteral(" Nerd Font Mono");
        if (!mono.isEmpty() && known(mono))
            return mono;
        if ((p.endsWith(QLatin1String(" NFM")) || p.endsWith(QLatin1String("Nerd Font Mono"))) && known(p))
            return p;
    }
    if (known(QStringLiteral("Symbols Nerd Font Mono")))
        return QStringLiteral("Symbols Nerd Font Mono");
    for (const QString& n : families) {
        if (n.endsWith(QLatin1String(" NFM")) || n.endsWith(QLatin1String("Nerd Font Mono")))
            return n;
    }
    if (known(QStringLiteral("Symbols Nerd Font")))
        return QStringLiteral("Symbols Nerd Font");
    for (const QString& n : families) {
        if (n.contains(QLatin1String("Nerd Font")) || n.endsWith(QLatin1String(" NF")))
            return n;
    }
    return {};
}

} // namespace atlas::nerd
