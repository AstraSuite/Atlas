#include "operationprogress.hpp"

#include <QQmlEngine>

namespace atlas {

OperationProgress* OperationProgress::instance() {
    static auto* progress = [] {
        auto* p = new OperationProgress();
        QQmlEngine::setObjectOwnership(p, QQmlEngine::CppOwnership);
        return p;
    }();
    return progress;
}

void OperationProgress::setRunning(bool running) {
    if (m_running == running)
        return;
    m_running = running;
    Q_EMIT runningChanged();
}

void OperationProgress::setProgress(double progress) {
    if (qFuzzyCompare(m_progress + 1, progress + 1))
        return;
    m_progress = progress;
    Q_EMIT progressChanged();
}

void OperationProgress::setStatusText(const QString& text) {
    if (m_statusText == text)
        return;
    m_statusText = text;
    Q_EMIT statusTextChanged();
}

void OperationProgress::setCurrentItem(const QString& item) {
    if (m_currentItem == item)
        return;
    m_currentItem = item;
    Q_EMIT currentItemChanged();
}

void OperationProgress::finish(const QString& finalStatus) {
    setRunning(false);
    setProgress(0);
    setStatusText(finalStatus);
    setCurrentItem({});
}

} // namespace atlas
