#include "picker.hpp"

#include "app/cli.hpp"

#include <QCoreApplication>
#include <QFileInfo>
#include <QUrl>
#include <QVariantMap>
#include <cstdio>

namespace atlas {

Picker::Picker() {
    const cli::Options& options = cli::options();
    m_mode = options.pickMode;
    m_multiple = options.pickMultiple && m_mode == QLatin1String("open");
    m_title = options.pickTitle;
    m_acceptLabel = options.pickAcceptLabel;
    m_suggestedName = options.pickName;
    for (const cli::Options::PickFilter& filter : options.pickFilters)
        m_filters.append(QVariantMap { { QStringLiteral("label"), filter.label }, { QStringLiteral("patterns"), filter.patterns } });
    m_currentFilter = qBound(0, options.pickCurrentFilter, qMax(0, int(m_filters.size()) - 1));
}

void Picker::setCurrentFilter(int index) {
    index = qBound(0, index, qMax(0, int(m_filters.size()) - 1));
    if (m_currentFilter == index)
        return;
    m_currentFilter = index;
    Q_EMIT currentFilterChanged();
}

QStringList Picker::patterns() const {
    if (m_filters.isEmpty())
        return {};
    return m_filters.at(m_currentFilter).toMap().value(QStringLiteral("patterns")).toStringList();
}

void Picker::accept(const QStringList& paths) {
    if (m_done || paths.isEmpty())
        return;
    m_done = true;
    for (const QString& path : paths) {
        const QUrl url = path.contains(QLatin1String("://")) ? QUrl(path) : QUrl::fromLocalFile(path);
        std::printf("%s\n", url.toString(QUrl::FullyEncoded).toUtf8().constData());
    }
    std::fflush(stdout);
    QCoreApplication::exit(0);
}

bool Picker::isDir(const QString& path) const {
    return QFileInfo(path).isDir();
}

bool Picker::exists(const QString& path) const {
    return QFileInfo::exists(path);
}

void Picker::cancel() {
    if (m_done)
        return;
    m_done = true;
    QCoreApplication::exit(1);
}

} // namespace atlas
