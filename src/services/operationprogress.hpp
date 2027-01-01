#pragma once

// The one progress readout the operations panel and status bar show
// (FileOperations.progress). File jobs and uploads both drive it.

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class OperationProgress : public QObject {
    Q_OBJECT
    QML_ANONYMOUS

    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString currentItem READ currentItem NOTIFY currentItemChanged)

public:
    static OperationProgress* instance();

    [[nodiscard]] bool running() const { return m_running; }
    [[nodiscard]] double progress() const { return m_progress; }
    [[nodiscard]] QString statusText() const { return m_statusText; }
    [[nodiscard]] QString currentItem() const { return m_currentItem; }

    void setRunning(bool running);
    void setProgress(double progress);
    void setStatusText(const QString& text);
    void setCurrentItem(const QString& item);
    // Back to idle, leaving finalStatus showing.
    void finish(const QString& finalStatus = {});

Q_SIGNALS:
    void runningChanged();
    void progressChanged();
    void statusTextChanged();
    void currentItemChanged();

private:
    OperationProgress() = default;
    bool m_running = false;
    double m_progress = 0;
    QString m_statusText;
    QString m_currentItem;
};

} // namespace atlas
