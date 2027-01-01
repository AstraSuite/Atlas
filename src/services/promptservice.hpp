#pragma once

// PromptService: the questions KIO asks while it works (file conflicts,
// skip-on-error, a worker's message box such as an SFTP host key, SSL
// warnings), asked in Atlas's own QML instead of KIO's Qt Widgets dialogs.
//
// installKioPrompts() makes every KIO job, including ones KIO makes inside
// itself, carry an Atlas prompt handler. Questions queue here one at a time;
// KioPromptModal shows `current` and answers with respond().

#include "util/singleton.hpp"

#include <QList>
#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>

class KJob;

namespace atlas {

class PromptService : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(PromptService)

    // kind: "conflict", "skip", "message" or "ssl"; the rest depends on it.
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
    Q_PROPERTY(bool active READ active NOTIFY currentChanged)
    Q_PROPERTY(int pending READ pending NOTIFY currentChanged)

public:
    // Answers for respond(), the same numbers as KIO's RenameDialog_Result
    // (conflict and skip) and WorkerBase::ButtonCode (message, +100).
    enum Action {
        Cancel = 0,
        Rename = 1,
        Skip = 2,
        SkipAll = 3,
        Overwrite = 4,
        OverwriteAll = 5,
        Resume = 6,
        ResumeAll = 7,
        RenameAll = 8,
        Retry = 9,
        OverwriteWhenOlder = 10,
        ReplaceInvalidChars = 11,
        ReplaceAllInvalidChars = 12,
        MessageOk = 101,
        MessageCancel = 102,
        MessagePrimary = 103,
        MessageSecondary = 104,
        MessageContinue = 105,
        SslIgnore = 201,
        SslReject = 200,
    };
    Q_ENUM(Action)

    using Reply = std::function<void(int action, const QString& text)>;

    [[nodiscard]] QVariantMap current() const { return m_queue.isEmpty() ? QVariantMap() : m_queue.first().request; }
    [[nodiscard]] bool active() const { return !m_queue.isEmpty(); }
    [[nodiscard]] int pending() const { return static_cast<int>(m_queue.size()); }

    void ask(const QVariantMap& request, Reply reply);
    // text: the new name for Rename.
    Q_INVOKABLE void respond(int action, const QString& text = {});
    // Drops the questions of a job that ended (e.g. cancelled).
    void forget(QObject* owner);

Q_SIGNALS:
    void currentChanged();

private:
    struct Entry {
        QVariantMap request;
        Reply reply;
        QObject* owner = nullptr;
    };
    PromptService() = default;

    QList<Entry> m_queue;
};

// Installs Atlas's prompts as KIO's default job UI. Call once, after the
// QApplication exists (KIO's widgets register theirs while it is built).
void installKioPrompts();
// Gives job Atlas's prompts explicitly (for jobs made without a delegate).
void attachPrompts(KJob* job);

} // namespace atlas
