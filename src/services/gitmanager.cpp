#include "gitmanager.hpp"

#include "util/paths.hpp"

#include <QFileInfo>
#include <QFutureWatcher>
#include <QPointer>
#include <QProcess>
#include <QtConcurrent>

namespace atlas {

namespace {

QString findGitRoot(const QString& start) {
    if (start.isEmpty() || paths::isRemote(start))
        return {};
    QString dir = paths::cleanPath(start);
    while (true) {
        if (QFileInfo::exists(dir + QStringLiteral("/.git")))
            return dir;
        if (dir == QLatin1String("/") || dir.isEmpty())
            return {};
        dir = paths::parent(dir);
    }
}

struct GitResult {
    bool ok = false;
    QString out;
    QString err;
};

GitResult git(const QString& root, const QStringList& args, int timeoutMs) {
    QProcess proc;
    proc.setWorkingDirectory(root);
    proc.setStandardInputFile(QProcess::nullDevice());
    proc.start(QStringLiteral("git"), args);
    if (!proc.waitForFinished(timeoutMs)) {
        proc.kill();
        proc.waitForFinished(500);
        return { false, {}, proc.errorString() };
    }
    return { proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0, QString::fromUtf8(proc.readAllStandardOutput()).trimmed(),
        QString::fromUtf8(proc.readAllStandardError()).trimmed() };
}

struct RepoInfo {
    bool valid = false;
    QString branch;
    QStringList branches;
    QVariantList commits;
};

RepoInfo readRepo(const QString& search) {
    const QString root = findGitRoot(search);
    if (root.isEmpty())
        return {};
    RepoInfo info;
    info.valid = true;
    const GitResult head = git(root, { QStringLiteral("rev-parse"), QStringLiteral("--abbrev-ref"), QStringLiteral("HEAD") }, 2000);
    info.branch = head.out;
    if (info.branch == QLatin1String("HEAD")) {
        const GitResult hash = git(root, { QStringLiteral("rev-parse"), QStringLiteral("--short"), QStringLiteral("HEAD") }, 2000);
        info.branch = hash.out;
    }
    const GitResult branches = git(root, { QStringLiteral("branch"), QStringLiteral("--list"), QStringLiteral("--no-color") }, 2000);
    if (branches.ok) {
        for (QString line : branches.out.split(QLatin1Char('\n'))) {
            line = line.trimmed();
            if (line.startsWith(QLatin1Char('*')))
                line = line.mid(1).trimmed();
            if (!line.isEmpty())
                info.branches.append(line);
        }
    }
    const GitResult log = git(root, { QStringLiteral("log"), QStringLiteral("-n"), QStringLiteral("20"), QStringLiteral("--format=%h|%s|%an|%cr") }, 2000);
    if (log.ok) {
        for (const QString& line : log.out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            const QStringList parts = line.split(QLatin1Char('|'));
            if (parts.size() < 4)
                continue;
            info.commits.append(QVariantMap { { QStringLiteral("hash"), parts[0] }, { QStringLiteral("subject"), parts[1] },
                { QStringLiteral("author"), parts[2] }, { QStringLiteral("time"), parts[3] } });
        }
    }
    return info;
}

} // namespace

void GitManager::setCurrentPath(const QString& path) {
    if (m_currentPath == path)
        return;
    m_currentPath = path;
    Q_EMIT currentPathChanged();
    checkRepo();
}

void GitManager::checkRepo() {
    const quint64 generation = ++m_checkGeneration;
    auto* watcher = new QFutureWatcher<RepoInfo>(this);
    connect(watcher, &QFutureWatcher<RepoInfo>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        if (generation != m_checkGeneration)
            return;
        const RepoInfo info = watcher->result();
        m_isGitRepo = info.valid;
        m_branchName = info.branch;
        m_branches = info.branches;
        m_commits = info.commits;
        Q_EMIT repoChanged();
    });
    watcher->setFuture(QtConcurrent::run(readRepo, m_currentPath));
}

void GitManager::setStatus(bool operating, const QString& message) {
    m_isOperating = operating;
    m_lastStatusMessage = message;
    Q_EMIT operatingChanged();
    Q_EMIT statusMessageChanged();
}

// Runs one git command in the background, then reports and rechecks.
void GitManager::runOperation(const QString& startMessage, const QStringList& args,
    std::function<QString(bool, const QString&, const QString&)> describe) {
    const QString root = findGitRoot(m_currentPath);
    if (root.isEmpty())
        return;
    setStatus(true, startMessage);
    auto* proc = new QProcess(this);
    proc->setWorkingDirectory(root);
    proc->setStandardInputFile(QProcess::nullDevice());
    connect(proc, &QProcess::finished, this, [this, proc, describe](int code, QProcess::ExitStatus status) {
        proc->deleteLater();
        const bool ok = status == QProcess::NormalExit && code == 0;
        setStatus(false, describe(ok, QString::fromUtf8(proc->readAllStandardOutput()).trimmed(), QString::fromUtf8(proc->readAllStandardError()).trimmed()));
        checkRepo();
    });
    connect(proc, &QProcess::errorOccurred, this, [this, proc](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        proc->deleteLater();
        setStatus(false, proc->errorString());
    });
    proc->start(QStringLiteral("git"), args);
}

void GitManager::switchBranch(const QString& branch) {
    if (branch.isEmpty())
        return;
    runOperation(QStringLiteral("Switching to branch %1...").arg(branch), { QStringLiteral("switch"), branch },
        [branch](bool ok, const QString&, const QString& err) {
            if (ok)
                return QStringLiteral("Switched to %1").arg(branch);
            return err.isEmpty() ? QStringLiteral("Failed to switch branch") : err;
        });
}

void GitManager::pull() {
    runOperation(QStringLiteral("Pulling latest changes..."), { QStringLiteral("pull") }, [](bool ok, const QString& out, const QString& err) {
        if (ok)
            return out.isEmpty() ? QStringLiteral("Pull successful") : out;
        return err.isEmpty() ? QStringLiteral("Pull failed") : err;
    });
}

void GitManager::fetch() {
    runOperation(QStringLiteral("Fetching remote updates..."), { QStringLiteral("fetch") }, [](bool ok, const QString&, const QString&) {
        return ok ? QStringLiteral("Fetch completed") : QStringLiteral("Fetch failed");
    });
}

} // namespace atlas
