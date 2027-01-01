#include "promptservice.hpp"

#include "util/format.hpp"
#include "util/paths.hpp"

#include <KIO/AskUserActionInterface>
#include <KIO/JobUiDelegateExtension>
#include <KIO/JobUiDelegateFactory>
#include <KJob>
#include <KFileUtils>
#include <KJobUiDelegate>
#include <QCoreApplication>
#include <QPointer>

namespace atlas {

// ---- Queue ----

void PromptService::ask(const QVariantMap& request, Reply reply) {
    QObject* owner = nullptr;
    if (request.contains(QStringLiteral("_owner")))
        owner = request.value(QStringLiteral("_owner")).value<QObject*>();
    QVariantMap clean = request;
    clean.remove(QStringLiteral("_owner"));
    m_queue.append({ clean, std::move(reply), owner });
    Q_EMIT currentChanged();
}

void PromptService::respond(int action, const QString& text) {
    if (m_queue.isEmpty())
        return;
    Entry entry = m_queue.takeFirst();
    Q_EMIT currentChanged();
    if (entry.reply)
        entry.reply(action, text);
}

void PromptService::forget(QObject* owner) {
    const qsizetype before = m_queue.size();
    m_queue.removeIf([owner](const Entry& e) { return e.owner == owner; });
    if (m_queue.size() != before)
        Q_EMIT currentChanged();
}

namespace {

QString displayLocation(const QUrl& url) {
    return url.isLocalFile() ? paths::shortenHome(url.toLocalFile()) : url.toDisplayString(QUrl::PreferLocalFile);
}

QString displayTime(const QDateTime& dt) {
    return dt.isValid() ? format::msecs(dt.toMSecsSinceEpoch()) : QString();
}

// One per job delegate, so results only reach the job that asked (KIO's
// messageBoxResult carries no request id).
class AskUser : public KIO::AskUserActionInterface {
public:
    explicit AskUser(QObject* parent)
        : KIO::AskUserActionInterface(parent) {}

    void askUserRename(KJob* job, const QString& title, const QUrl& src, const QUrl& dest, KIO::RenameDialog_Options options,
        KIO::filesize_t sizeSrc, KIO::filesize_t sizeDest, const QDateTime& ctimeSrc, const QDateTime& ctimeDest, const QDateTime& mtimeSrc,
        const QDateTime& mtimeDest) override {
        Q_UNUSED(ctimeSrc)
        Q_UNUSED(ctimeDest)
        QVariantMap request {
            { QStringLiteral("kind"), QStringLiteral("conflict") },
            { QStringLiteral("title"), title },
            { QStringLiteral("name"), dest.fileName() },
            { QStringLiteral("suggestedName"), KFileUtils::suggestName(dest.adjusted(QUrl::RemoveFilename), dest.fileName()) },
            { QStringLiteral("source"), displayLocation(src) },
            { QStringLiteral("destination"), displayLocation(dest) },
            { QStringLiteral("destinationDir"), displayLocation(dest.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash)) },
            { QStringLiteral("sourceSize"), sizeSrc == static_cast<KIO::filesize_t>(-1) ? QString() : format::size(static_cast<qint64>(sizeSrc)) },
            { QStringLiteral("destinationSize"), sizeDest == static_cast<KIO::filesize_t>(-1) ? QString() : format::size(static_cast<qint64>(sizeDest)) },
            { QStringLiteral("sourceModified"), displayTime(mtimeSrc) },
            { QStringLiteral("destinationModified"), displayTime(mtimeDest) },
            { QStringLiteral("sourceNewer"), mtimeSrc.isValid() && mtimeDest.isValid() && mtimeSrc > mtimeDest },
            { QStringLiteral("canOverwrite"), bool(options & KIO::RenameDialog_Overwrite) },
            { QStringLiteral("overwriteItself"), bool(options & KIO::RenameDialog_OverwriteItself) },
            { QStringLiteral("canSkip"), bool(options & KIO::RenameDialog_Skip) },
            { QStringLiteral("canRename"), !(options & KIO::RenameDialog_NoRename) },
            { QStringLiteral("canResume"), bool(options & KIO::RenameDialog_Resume) },
            { QStringLiteral("multiple"), bool(options & KIO::RenameDialog_MultipleItems) },
            { QStringLiteral("sourceIsDir"), bool(options & KIO::RenameDialog_SourceIsDirectory) },
            { QStringLiteral("destinationIsDir"), bool(options & KIO::RenameDialog_DestIsDirectory) },
            { QStringLiteral("_owner"), QVariant::fromValue<QObject*>(job) },
        };
        QPointer<AskUser> self(this);
        QPointer<KJob> guard(job);
        PromptService::instance()->ask(request, [self, guard, job, dest](int action, const QString& text) {
            if (!self || !guard)
                return;
            QUrl newUrl;
            if (action == PromptService::Rename) {
                newUrl = dest.adjusted(QUrl::RemoveFilename);
                newUrl.setPath(newUrl.path() + text);
            }
            Q_EMIT self->askUserRenameResult(static_cast<KIO::RenameDialog_Result>(action), newUrl, job);
        });
    }

    void askUserSkip(KJob* job, KIO::SkipDialog_Options options, const QString& errorText) override {
        const QVariantMap request {
            { QStringLiteral("kind"), QStringLiteral("skip") },
            { QStringLiteral("text"), errorText },
            { QStringLiteral("multiple"), bool(options & KIO::SkipDialog_MultipleItems) },
            { QStringLiteral("canRetry"), !(options & KIO::SkipDialog_Hide_Retry) },
            { QStringLiteral("canReplaceChars"), bool(options & KIO::SkipDialog_Replace_Invalid_Chars) },
            { QStringLiteral("_owner"), QVariant::fromValue<QObject*>(job) },
        };
        QPointer<AskUser> self(this);
        QPointer<KJob> guard(job);
        PromptService::instance()->ask(request, [self, guard, job](int action, const QString&) {
            if (self && guard)
                Q_EMIT self->askUserSkipResult(static_cast<KIO::SkipDialog_Result>(action), job);
        });
    }

    void askUserDelete(const QList<QUrl>& urls, DeletionType, ConfirmationType, QWidget*) override {
        // Atlas confirms deletions itself, before it starts the job.
        Q_EMIT askUserDeleteResult(true, urls, DeletionType::Delete, nullptr);
    }

    void requestUserMessageBox(MessageDialogType type, const QString& text, const QString& title, const QString& primaryActionText,
        const QString& secondaryActionText, const QString& primaryActionIconName, const QString& secondaryActionIconName,
        const QString& dontAskAgainName, const QString& details, QWidget*) override {
        Q_UNUSED(primaryActionIconName)
        Q_UNUSED(secondaryActionIconName)
        Q_UNUSED(dontAskAgainName)
        const bool warning = type == WarningTwoActions || type == WarningTwoActionsCancel || type == WarningContinueCancel;
        const bool hasCancel = type == QuestionTwoActionsCancel || type == WarningTwoActionsCancel || type == WarningContinueCancel;
        const bool twoActions = type == QuestionTwoActions || type == QuestionTwoActionsCancel || type == WarningTwoActions || type == WarningTwoActionsCancel;
        const QVariantMap request {
            { QStringLiteral("kind"), QStringLiteral("message") },
            { QStringLiteral("level"), type == Error ? QStringLiteral("error") : warning ? QStringLiteral("warning") : type == Information ? QStringLiteral("info") : QStringLiteral("question") },
            { QStringLiteral("title"), title },
            { QStringLiteral("text"), text },
            { QStringLiteral("details"), details },
            { QStringLiteral("primary"), twoActions ? primaryActionText : (type == WarningContinueCancel ? (primaryActionText.isEmpty() ? tr("Continue") : primaryActionText) : QString()) },
            { QStringLiteral("secondary"), twoActions ? secondaryActionText : QString() },
            { QStringLiteral("hasCancel"), hasCancel },
            { QStringLiteral("continueCancel"), type == WarningContinueCancel },
        };
        QPointer<AskUser> self(this);
        PromptService::instance()->ask(request, [self](int action, const QString&) {
            if (self)
                Q_EMIT self->messageBoxResult(action >= 100 ? action - 100 : action);
        });
    }

    void askIgnoreSslErrors(const QVariantMap& sslErrorData, QWidget*) override {
        QStringList errors;
        for (const QVariant& e : sslErrorData.value(QStringLiteral("sslErrors")).toList()) {
            for (const QVariant& s : e.toList())
                errors.append(s.toString());
        }
        const QVariantMap request {
            { QStringLiteral("kind"), QStringLiteral("ssl") },
            { QStringLiteral("title"), tr("Untrusted connection") },
            { QStringLiteral("text"), tr("The server's certificate could not be verified for %1.").arg(sslErrorData.value(QStringLiteral("hostname")).toString()) },
            { QStringLiteral("details"), errors.join(QLatin1Char('\n')) },
        };
        QPointer<AskUser> self(this);
        PromptService::instance()->ask(request, [self](int action, const QString&) {
            if (self)
                Q_EMIT self->askIgnoreSslErrorsResult(action == PromptService::SslIgnore ? 1 : 0);
        });
    }

private:
    static QString tr(const char* s) { return QCoreApplication::translate("PromptService", s); }
};

KJobUiDelegate* makeDelegate(KJobUiDelegate::Flags flags) {
    // No AutoErrorHandling / AutoWarningHandling: those show widget boxes;
    // Atlas reports job errors itself.
    auto* delegate = new KJobUiDelegate(flags & ~(KJobUiDelegate::AutoErrorHandlingEnabled | KJobUiDelegate::AutoWarningHandlingEnabled));
    new AskUser(delegate);
    return delegate;
}

class Factory : public KIO::JobUiDelegateFactory {
public:
    KJobUiDelegate* createDelegate() const override { return makeDelegate({}); }
    KJobUiDelegate* createDelegate(KJobUiDelegate::Flags flags, QWidget*) const override { return makeDelegate(flags); }
};

class Extension : public KIO::JobUiDelegateExtension {
public:
    // Atlas confirms deletions itself, before it starts the job.
    bool askDeleteConfirmation(const QList<QUrl>&, DeletionType, ConfirmationType) override { return true; }
};

} // namespace

void installKioPrompts() {
    static Factory factory;
    static Extension extension;
    KIO::setDefaultJobUiDelegateFactory(&factory);
    KIO::setDefaultJobUiDelegateExtension(&extension);
}

void attachPrompts(KJob* job) {
    job->setUiDelegate(makeDelegate({}));
    QObject::connect(job, &KJob::finished, PromptService::instance(), [job] { PromptService::instance()->forget(job); });
}

} // namespace atlas
