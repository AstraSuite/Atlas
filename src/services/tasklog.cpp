#include "tasklog.hpp"

#include <QTime>

namespace atlas {

TaskLog* TaskLog::instance() {
    static auto* log = new TaskLog();
    return log;
}

void TaskLog::add(bool success, const QString& message, const QString& url) {
    // The same report twice within a second is one event.
    const QString key = message + QLatin1Char('\n') + url;
    if (key == m_lastKey && m_lastAt.isValid() && m_lastAt.elapsed() < 1000)
        return;
    m_lastKey = key;
    m_lastAt.start();
    m_tasks.prepend(QVariantMap {
        { QStringLiteral("success"), success },
        { QStringLiteral("message"), message },
        { QStringLiteral("url"), url },
        { QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm:ss")) },
    });
    while (m_tasks.size() > 30)
        m_tasks.removeLast();
    Q_EMIT changed();
}

void TaskLog::clear() {
    if (m_tasks.isEmpty())
        return;
    m_tasks.clear();
    Q_EMIT changed();
}

} // namespace atlas
