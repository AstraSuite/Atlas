#pragma once

// The list of finished operations the operations panel shows. Services
// report to it; FileOperations exposes it to QML as completedTasks.

#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>

namespace atlas {

class TaskLog : public QObject {
    Q_OBJECT

public:
    static TaskLog* instance();

    [[nodiscard]] QVariantList tasks() const { return m_tasks; }
    // url: a link the panel offers to copy and open (uploads), or empty.
    void add(bool success, const QString& message, const QString& url = {});
    void clear();

Q_SIGNALS:
    void changed();
    // An operation (file job, upload) ended; FileOperations re-emits it.
    void operationFinished(bool success, const QString& message);

private:
    TaskLog() = default;
    QVariantList m_tasks;
    QString m_lastKey;
    QElapsedTimer m_lastAt;
};

} // namespace atlas
