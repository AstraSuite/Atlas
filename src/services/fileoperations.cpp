#include "fileoperations.hpp"

#include "services/catboxuploader.hpp"
#include "services/tasklog.hpp"
#include "promptservice.hpp"
#include "util/paths.hpp"
#include "util/process.hpp"
#include "util/qthelpers.hpp"
#include "util/recent.hpp"
#include "util/settings.hpp"

#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/EmptyTrashJob>
#include <KIO/MkdirJob>
#include <KIO/RestoreJob>
#include <KIO/SimpleJob>
#include <KIO/StoredTransferJob>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QProcess>
#include <QSet>
#include <memory>

namespace atlas {

namespace {

QList<QUrl> toUrls(const QStringList& list) {
    QList<QUrl> urls;
    urls.reserve(list.size());
    for (const QString& p : list)
        urls.append(paths::toUrl(p));
    return urls;
}

QUrl normalized(const QUrl& url) {
    return url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
}

// The location of name inside dir, for local paths and URLs alike.
QString childOf(const QString& dir, const QString& name) {
    if (!paths::isRemote(dir))
        return paths::cleanPath(dir + QLatin1Char('/') + name);
    QUrl url = paths::toUrl(dir);
    QString path = url.path();
    if (!path.endsWith(QLatin1Char('/')))
        path += QLatin1Char('/');
    url.setPath(path + name);
    return url.toString();
}

bool entryExists(const QString& path) {
    if (paths::isRemote(path))
        return true;
    const QFileInfo info(path);
    return info.exists() || info.isSymLink();
}

QString canonical(const QString& path) {
    const QString c = QFileInfo(path).canonicalFilePath();
    return c.isEmpty() ? paths::cleanPath(path) : c;
}

bool allLocal(const QStringList& list, const QString& dest) {
    if (paths::isRemote(dest))
        return false;
    return std::none_of(list.cbegin(), list.cend(), [](const QString& p) { return paths::isRemote(p); });
}

QString jobError(KJob* job, const QString& fallback) {
    if (job->error() == KJob::KilledJobError)
        return fallback + QStringLiteral(" (cancelled)");
    const QString err = job->errorString();
    return err.isEmpty() ? fallback : fallback + QStringLiteral(": ") + err;
}

} // namespace

FileOperations::FileOperations()
    : m_transferEngine(qBound(0, settings::value(QStringLiteral("preferences/transferEngine"), 0).toInt(), 2))
    , m_customCommand(settings::value(QStringLiteral("preferences/customTransferCommand"), QString()).toString()) {
    connect(TaskLog::instance(), &TaskLog::changed, this, &FileOperations::completedTasksChanged);
    connect(TaskLog::instance(), &TaskLog::operationFinished, this, &FileOperations::operationFinished);
    native::clipboardWatch([this] { syncFromSystemClipboard(); });
    syncFromSystemClipboard();
}

// ---- Properties ----

QVariantList FileOperations::completedTasks() const {
    return TaskLog::instance()->tasks();
}

void FileOperations::setTransferEngine(int engine) {
    if (m_transferEngine == engine)
        return;
    m_transferEngine = engine;
    settings::set(QStringLiteral("preferences/transferEngine"), engine);
    Q_EMIT transferEngineChanged();
}

void FileOperations::setCustomCommand(const QString& command) {
    if (m_customCommand == command)
        return;
    m_customCommand = command;
    settings::set(QStringLiteral("preferences/customTransferCommand"), command);
    Q_EMIT customCommandChanged();
}

void FileOperations::addCompletedTask(bool success, const QString& message, const QString& url) {
    TaskLog::instance()->add(success, message, url);
}

void FileOperations::clearCompletedTasks() {
    TaskLog::instance()->clear();
}

void FileOperations::finished(bool success, const QString& message, bool log) {
    // Failures always reach the operations panel; successes only for the
    // long-running kinds worth a record.
    if (log || !success)
        TaskLog::instance()->add(success, message);
    Q_EMIT TaskLog::instance()->operationFinished(success, message);
}

// ---- Jobs ----

void FileOperations::track(KJob* job, const QString& status, std::function<void(KJob*)> done) {
    // Conflicts and other questions go to Atlas's prompts (PromptService);
    // errors are reported here.
    attachPrompts(job);
    m_jobs.append(job);
    auto* p = progress();
    p->setRunning(true);
    p->setProgress(0);
    p->setStatusText(status);
    connect(job, &KJob::percentChanged, this, [](KJob*, unsigned long percent) {
        OperationProgress::instance()->setProgress(static_cast<double>(percent) / 100.0);
    });
    if (auto* copy = qobject_cast<KIO::CopyJob*>(job)) {
        const auto current = [](KIO::Job*, const QUrl& from, const QUrl&) { OperationProgress::instance()->setCurrentItem(from.fileName()); };
        connect(copy, &KIO::CopyJob::copying, this, current);
        connect(copy, &KIO::CopyJob::moving, this, current);
    }
    connect(job, &KJob::result, this, [this, job, done = std::move(done)] {
        m_jobs.removeAll(job);
        m_jobs.removeAll(nullptr);
        m_processes.removeAll(nullptr);
        if (m_jobs.isEmpty() && m_processes.isEmpty())
            progress()->finish();
        done(job);
    });
}

void FileOperations::runProcess(const QString& program, const QStringList& args, const QString& workingDir, const QString& status,
    std::function<void(bool)> done) {
    auto* proc = new QProcess(this);
    m_processes.append(proc);
    if (!workingDir.isEmpty())
        proc->setWorkingDirectory(workingDir);
    proc->setStandardInputFile(QProcess::nullDevice());
    auto* p = progress();
    p->setRunning(true);
    p->setProgress(0);
    p->setStatusText(status);
    const auto finish = [this, proc, done](bool ok) {
        m_processes.removeAll(proc);
        m_processes.removeAll(nullptr);
        m_jobs.removeAll(nullptr);
        if (m_jobs.isEmpty() && m_processes.isEmpty())
            progress()->finish();
        if (!ok) {
            const QString err = QString::fromUtf8(proc->readAllStandardError()).trimmed();
            if (!err.isEmpty())
                qWarning("atlas: %s failed: %s", qPrintable(proc->program()), qPrintable(err.left(500)));
        }
        proc->deleteLater();
        done(ok);
    };
    connect(proc, &QProcess::finished, this, [proc, finish](int code, QProcess::ExitStatus status) {
        Q_UNUSED(proc);
        finish(status == QProcess::NormalExit && code == 0);
    });
    connect(proc, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            finish(false);
    });
    proc->start(program, args);
}

void FileOperations::cancelOperation() {
    const auto jobs = m_jobs;
    for (const QPointer<KJob>& job : jobs) {
        if (job)
            job->kill(KJob::EmitResult);
    }
    const auto processes = m_processes;
    for (const QPointer<QProcess>& proc : processes) {
        if (proc)
            proc->kill();
    }
}

// ---- Undo / redo ----

void FileOperations::recordUndo(const UndoAction& action, Replay replay) {
    // Undoing an operation must not record its reversal; redoing one records
    // it again but keeps the rest of the redo stack.
    if (replay == Replay::Undo)
        return;
    m_undoStack.append(action);
    if (replay == Replay::None)
        m_redoStack.clear();
    Q_EMIT undoStackChanged();
}

void FileOperations::pushRedo(const UndoAction& action) {
    m_redoStack.append(action);
    Q_EMIT undoStackChanged();
}

void FileOperations::undo() {
    if (m_undoStack.isEmpty())
        return;
    const UndoAction action = m_undoStack.takeLast();
    Q_EMIT undoStackChanged();
    switch (action.kind) {
    case UndoAction::Rename: {
        auto* job = KIO::rename(paths::toUrl(action.newPath), paths::toUrl(action.oldPath), KIO::HideProgressInfo);
        track(job, QStringLiteral("Undoing rename..."), [this, action](KJob* j) {
            if (j->error())
                return finished(false, jobError(j, QStringLiteral("Could not undo rename")));
            pushRedo(action);
            finished(true, QStringLiteral("Undid rename"));
        });
        break;
    }
    case UndoAction::CreateDirectory:
    case UndoAction::CreateFile: {
        // To the trash rather than gone, in case something was put inside.
        auto* job = KIO::trash(paths::toUrl(action.newPath), KIO::HideProgressInfo);
        const bool dir = action.kind == UndoAction::CreateDirectory;
        track(job, QStringLiteral("Undoing..."), [this, action, dir](KJob* j) {
            if (j->error())
                return finished(false, jobError(j, QStringLiteral("Could not undo")));
            pushRedo(action);
            finished(true, dir ? QStringLiteral("Undid folder creation") : QStringLiteral("Undid file creation"));
        });
        break;
    }
    case UndoAction::Move: {
        // Each item goes back to the folder it came from.
        QMap<QString, QStringList> byFolder;
        for (qsizetype i = 0; i < action.sources.size() && i < action.dests.size(); ++i)
            byFolder[paths::parent(action.sources.at(i))].append(action.dests.at(i));
        for (auto it = byFolder.cbegin(); it != byFolder.cend(); ++it)
            moveImpl(it.value(), it.key(), Replay::Undo);
        pushRedo(action);
        break;
    }
    case UndoAction::Copy:
        // Copies go to the trash, in case one was edited after the copy.
        trashImpl(action.dests, Replay::Undo);
        pushRedo(action);
        break;
    case UndoAction::BulkRename:
        for (qsizetype i = action.sources.size() - 1; i >= 0; --i)
            QFile::rename(action.dests.at(i), action.sources.at(i));
        pushRedo(action);
        finished(true, QStringLiteral("Undid rename"));
        break;
    case UndoAction::MoveToTrash: {
        auto* job = KIO::restoreFromTrash(action.trashUrls, KIO::HideProgressInfo);
        track(job, QStringLiteral("Restoring from trash..."), [this, action](KJob* j) {
            if (j->error())
                return finished(false, jobError(j, QStringLiteral("Could not restore from trash")));
            pushRedo(action);
            finished(true, QStringLiteral("Undid trash"));
        });
        break;
    }
    }
}

void FileOperations::redo() {
    if (m_redoStack.isEmpty())
        return;
    const UndoAction action = m_redoStack.takeLast();
    Q_EMIT undoStackChanged();
    switch (action.kind) {
    case UndoAction::Rename: {
        auto* job = KIO::rename(paths::toUrl(action.oldPath), paths::toUrl(action.newPath), KIO::HideProgressInfo);
        track(job, QStringLiteral("Redoing rename..."), [this, action](KJob* j) {
            if (j->error())
                return finished(false, jobError(j, QStringLiteral("Could not redo rename")));
            m_undoStack.append(action);
            Q_EMIT undoStackChanged();
            finished(true, QStringLiteral("Redid rename"));
        });
        break;
    }
    case UndoAction::BulkRename:
        for (qsizetype i = 0; i < action.sources.size(); ++i)
            QFile::rename(action.sources.at(i), action.dests.at(i));
        m_undoStack.append(action);
        Q_EMIT undoStackChanged();
        finished(true, QStringLiteral("Redid rename"));
        break;
    case UndoAction::CreateDirectory:
        createDirectoryImpl(action.parentDir, action.name, Replay::Redo);
        break;
    case UndoAction::CreateFile:
        createFileImpl(action.parentDir, action.name, action.content, Replay::Redo);
        break;
    case UndoAction::Move:
        moveImpl(action.sources, action.targetDir, Replay::Redo);
        break;
    case UndoAction::Copy:
        copyImpl(action.sources, action.targetDir, Replay::Redo);
        break;
    case UndoAction::MoveToTrash:
        trashImpl(action.sources, Replay::Redo);
        break;
    }
}

// ---- Clipboard ----

void FileOperations::syncFromSystemClipboard() {
    const native::ClipboardState state = native::clipboardRead();
    const bool changed = state.files != m_clipboardFiles || state.cut != m_isCut || state.imagePngBase64 != m_clipboardImageData;
    m_clipboardFiles = state.files;
    m_isCut = state.cut;
    m_clipboardImageData = state.imagePngBase64;
    if (changed)
        Q_EMIT clipboardChanged();
}

bool FileOperations::isPathCut(const QString& path) const {
    return m_isCut && m_clipboardFiles.contains(path);
}

void FileOperations::setClipboard(const QStringList& list, bool cut) {
    m_clipboardFiles = list;
    m_isCut = cut;
    native::clipboardSetFiles(list, cut);
    Q_EMIT clipboardChanged();
}

void FileOperations::copyToClipboard(const QStringList& list) {
    setClipboard(list, false);
}
void FileOperations::cutToClipboard(const QStringList& list) {
    setClipboard(list, true);
}
void FileOperations::copyPaths(const QStringList& list) {
    setClipboard(list, false);
}
void FileOperations::cutPaths(const QStringList& list) {
    setClipboard(list, true);
}

void FileOperations::clearClipboard() {
    setClipboard({}, false);
}

void FileOperations::paste(const QString& destinationDir) {
    syncFromSystemClipboard();
    if (m_clipboardFiles.isEmpty() || destinationDir.isEmpty())
        return;
    const QStringList sources = m_clipboardFiles;
    if (m_isCut) {
        moveImpl(sources, destinationDir, Replay::None);
        clearClipboard();
    } else {
        copyImpl(sources, destinationDir, Replay::None);
    }
}

QString FileOperations::pasteImage(const QString& destinationDir) {
    syncFromSystemClipboard();
    if (m_clipboardImageData.isEmpty() || destinationDir.isEmpty() || paths::isRemote(destinationDir))
        return {};
    const QByteArray data = QByteArray::fromBase64(m_clipboardImageData.toLatin1());
    if (data.isEmpty())
        return {};
    QString filePath = destinationDir + QStringLiteral("/image.png");
    for (int n = 1; QFileInfo::exists(filePath); ++n)
        filePath = destinationDir + QStringLiteral("/image (%1).png").arg(n);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || file.write(data) != data.size()) {
        finished(false, QStringLiteral("Failed to create image file: %1").arg(filePath));
        return {};
    }
    return filePath;
}

void FileOperations::copyTextToClipboard(const QString& text) const {
    native::clipboardSetText(text);
}

// ---- Archives and uploads ----

void FileOperations::extractArchive(const QString& archivePath, const QString& destinationDir) {
    const QString dest = destinationDir.isEmpty() ? paths::parent(archivePath) : destinationDir;
    QDir().mkpath(dest);
    const QString lower = QFileInfo(archivePath).fileName().toLower();
    QString program = QStringLiteral("tar");
    QStringList args;
    const auto tar = [&](const QStringList& flags) { args = flags + QStringList { archivePath, QStringLiteral("-C"), dest }; };
    if (lower.endsWith(QLatin1String(".zip"))) {
        program = QStringLiteral("unzip");
        args = { QStringLiteral("-o"), archivePath, QStringLiteral("-d"), dest };
    } else if (lower.endsWith(QLatin1String(".tar.gz")) || lower.endsWith(QLatin1String(".tgz"))) {
        tar({ QStringLiteral("-xzf") });
    } else if (lower.endsWith(QLatin1String(".tar.xz")) || lower.endsWith(QLatin1String(".txz"))) {
        tar({ QStringLiteral("-xJf") });
    } else if (lower.endsWith(QLatin1String(".tar.zst"))) {
        tar({ QStringLiteral("--zstd"), QStringLiteral("-xf") });
    } else if (lower.endsWith(QLatin1String(".tar.bz2")) || lower.endsWith(QLatin1String(".tbz2"))) {
        tar({ QStringLiteral("-xjf") });
    } else if (lower.endsWith(QLatin1String(".tar"))) {
        tar({ QStringLiteral("-xf") });
    } else if (lower.endsWith(QLatin1String(".7z")) || lower.endsWith(QLatin1String(".rar"))) {
        program = QStringLiteral("7z");
        args = { QStringLiteral("x"), QStringLiteral("-y"), QStringLiteral("-o") + dest, archivePath };
    } else {
        finished(false, QStringLiteral("Extraction failed: unsupported archive type"));
        return;
    }
    const QString name = QFileInfo(archivePath).fileName();
    runProcess(program, args, {}, QStringLiteral("Extracting archive..."), [this, name](bool ok) {
        finished(ok, ok ? QStringLiteral("Extracted %1").arg(name) : QStringLiteral("Extraction failed"), true);
    });
}

void FileOperations::createArchive(const QStringList& sourcePaths, const QString& destinationFile, const QString& format) {
    if (sourcePaths.isEmpty() || destinationFile.isEmpty())
        return;
    const QString fmt = format.toLower();
    const QString lower = destinationFile.toLower();
    QStringList names;
    for (const QString& s : sourcePaths)
        names.append(QFileInfo(s).fileName());
    const QString workdir = paths::parent(sourcePaths.first());
    QString program;
    QStringList args;
    QString dir = workdir;
    if (fmt == QLatin1String("zip") || lower.endsWith(QLatin1String(".zip"))) {
        program = QStringLiteral("zip");
        args = QStringList { QStringLiteral("-r"), destinationFile } + names;
    } else if (fmt == QLatin1String("tar.gz") || fmt == QLatin1String("tgz") || lower.endsWith(QLatin1String(".tar.gz"))) {
        program = QStringLiteral("tar");
        args = QStringList { QStringLiteral("-czf"), destinationFile } + names;
    } else if (fmt == QLatin1String("tar.zst") || lower.endsWith(QLatin1String(".tar.zst"))) {
        program = QStringLiteral("tar");
        args = QStringList { QStringLiteral("--zstd"), QStringLiteral("-cf"), destinationFile } + names;
    } else if (fmt == QLatin1String("7z") || lower.endsWith(QLatin1String(".7z"))) {
        program = QStringLiteral("7z");
        args = QStringList { QStringLiteral("a"), destinationFile } + sourcePaths;
        dir.clear();
    } else {
        finished(false, QStringLiteral("Archive creation failed: unsupported format"));
        return;
    }
    const QString name = QFileInfo(destinationFile).fileName();
    runProcess(program, args, dir, QStringLiteral("Creating archive..."), [this, name](bool ok) {
        finished(ok, ok ? QStringLiteral("Created %1").arg(name) : QStringLiteral("Archive creation failed"), true);
    });
}

void FileOperations::uploadToCatbox(const QStringList& list) {
    CatboxUploader::instance()->uploadList(list, false, QStringLiteral("24h"));
}

void FileOperations::uploadToLitterbox(const QStringList& list, const QString& time) {
    CatboxUploader::instance()->uploadList(list, true, time);
}

// ---- Copy / move ----

void FileOperations::copyFiles(const QStringList& sources, const QString& destinationDir) {
    copyImpl(sources, destinationDir, Replay::None);
}

void FileOperations::duplicateFile(const QString& path) {
    copyImpl({ path }, paths::parent(path), Replay::None);
}

void FileOperations::copyImpl(const QStringList& sources, const QString& destinationDir, Replay replay) {
    if (sources.isEmpty() || destinationDir.isEmpty())
        return;
    const bool local = allLocal(sources, destinationDir);
    // rsync and custom commands may overwrite files, so they aren't undoable.
    if (local && m_transferEngine == 1) {
        QStringList args = { QStringLiteral("-ah"), QStringLiteral("--checksum") };
        args << sources << destinationDir + QLatin1Char('/');
        runProcess(QStringLiteral("rsync"), args, {}, QStringLiteral("Copying files..."), [this](bool ok) {
            finished(ok, ok ? QStringLiteral("Copy completed") : QStringLiteral("Copy failed or cancelled"), true);
        });
        return;
    }
    if (local && m_transferEngine == 2) {
        if (m_customCommand.trimmed().isEmpty()) {
            finished(false, QStringLiteral("Copy failed: no custom transfer command set"));
            return;
        }
        QStringList quoted;
        for (const QString& s : sources)
            quoted.append(process::shellQuote(s));
        QString cmd = m_customCommand;
        cmd.replace(QStringLiteral("%F"), quoted.join(QLatin1Char(' '))).replace(QStringLiteral("%d"), process::shellQuote(destinationDir));
        runProcess(QStringLiteral("/bin/sh"), { QStringLiteral("-c"), cmd }, destinationDir, QStringLiteral("Copying files..."), [this](bool ok) {
            finished(ok, ok ? QStringLiteral("Copy completed") : QStringLiteral("Copy failed or cancelled"), true);
        });
        return;
    }

    auto* job = KIO::copy(toUrls(sources), paths::toUrl(destinationDir), KIO::HideProgressInfo);
    // Duplicating into the same folder names the copies "name (1)" and so on;
    // any other clash asks.
    const bool sameFolder = std::all_of(sources.begin(), sources.end(), [&](const QString& s) {
        return normalized(paths::toUrl(s).adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash)) == normalized(paths::toUrl(destinationDir));
    });
    job->setAutoRename(sameFolder);
    QSet<QUrl> top;
    for (const QString& s : sources)
        top.insert(normalized(paths::toUrl(s)));
    auto done = std::make_shared<QList<QPair<QString, QString>>>();
    const auto record = [done, top](const QUrl& from, const QUrl& to) {
        if (top.contains(normalized(from)))
            done->append({ paths::fromUrl(from), paths::fromUrl(to) });
    };
    connect(job, &KIO::CopyJob::copyingDone, this, [record](KIO::Job*, const QUrl& from, const QUrl& to) { record(from, to); });
    connect(job, &KIO::CopyJob::copyingLinkDone, this, [record](KIO::Job*, const QUrl& from, const QString&, const QUrl& to) { record(from, to); });
    track(job, QStringLiteral("Copying files..."), [this, done, destinationDir, replay](KJob* j) {
        if (!done->isEmpty()) {
            UndoAction action { UndoAction::Copy };
            for (const auto& [from, to] : std::as_const(*done)) {
                action.sources.append(from);
                action.dests.append(to);
            }
            action.targetDir = destinationDir;
            recordUndo(action, replay);
        }
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Copy failed")));
        else
            finished(true, QStringLiteral("Copy completed"), true);
    });
}

void FileOperations::moveFiles(const QStringList& sources, const QString& destinationDir) {
    moveImpl(sources, destinationDir, Replay::None);
}

void FileOperations::moveImpl(const QStringList& rawSources, const QString& destinationDir, Replay replay) {
    if (rawSources.isEmpty() || destinationDir.isEmpty())
        return;
    const bool local = allLocal(rawSources, destinationDir);
    const QString target = local ? canonical(destinationDir) : normalized(paths::toUrl(destinationDir)).toString();
    QStringList sources;
    for (const QString& src : rawSources) {
        if (!entryExists(src))
            continue;
        if (local) {
            const QString srcCanon = canonical(src);
            // Moving into the folder it is already in is a no-op, and a
            // folder never moves into itself or one of its subfolders.
            if (canonical(paths::parent(src)) == target)
                continue;
            if (QFileInfo(src).isDir() && (target == srcCanon || target.startsWith(srcCanon + QLatin1Char('/'))))
                continue;
        } else {
            const QString srcUrl = normalized(paths::toUrl(src)).toString();
            if (normalized(paths::toUrl(paths::parent(src))).toString() == target || target == srcUrl || target.startsWith(srcUrl + QLatin1Char('/')))
                continue;
        }
        sources.append(src);
    }
    if (sources.isEmpty())
        return;

    const auto recordMoves = [this, destinationDir, replay](const QStringList& from) {
        UndoAction action { UndoAction::Move };
        for (const QString& s : from) {
            action.sources.append(s);
            action.dests.append(childOf(destinationDir, paths::fileName(s)));
        }
        action.targetDir = destinationDir;
        recordUndo(action, replay);
    };

    if (local && m_transferEngine == 1) {
        QStringList args = { QStringLiteral("-ah"), QStringLiteral("--checksum"), QStringLiteral("--remove-source-files") };
        args << sources << destinationDir + QLatin1Char('/');
        runProcess(QStringLiteral("rsync"), args, {}, QStringLiteral("Moving files..."), [this, sources, recordMoves](bool ok) {
            if (ok)
                recordMoves(sources);
            finished(ok, ok ? QStringLiteral("Move completed") : QStringLiteral("Move failed or cancelled"), true);
        });
        return;
    }
    if (local && m_transferEngine == 2) {
        // Renames within a filesystem are instant; the rest go through the
        // custom command and are then removed.
        QStringList moved;
        QStringList pending;
        for (const QString& src : sources) {
            if (QFile::rename(src, childOf(destinationDir, paths::fileName(src))))
                moved.append(src);
            else
                pending.append(src);
        }
        if (pending.isEmpty() || m_customCommand.trimmed().isEmpty()) {
            if (!moved.isEmpty())
                recordMoves(moved);
            const bool ok = pending.isEmpty();
            finished(ok, ok ? QStringLiteral("Move completed") : QStringLiteral("Move failed: no custom transfer command set"), true);
            return;
        }
        QStringList quoted;
        for (const QString& s : pending)
            quoted.append(process::shellQuote(s));
        QString cmd = m_customCommand;
        cmd.replace(QStringLiteral("%F"), quoted.join(QLatin1Char(' '))).replace(QStringLiteral("%d"), process::shellQuote(destinationDir));
        runProcess(QStringLiteral("/bin/sh"), { QStringLiteral("-c"), cmd }, destinationDir, QStringLiteral("Moving files..."),
            [this, moved, pending, recordMoves](bool ok) {
                QStringList all = moved;
                if (ok) {
                    auto* del = KIO::del(toUrls(pending), KIO::HideProgressInfo);
                    attachPrompts(del);
                    all += pending;
                }
                if (!all.isEmpty())
                    recordMoves(all);
                finished(ok, ok ? QStringLiteral("Move completed") : QStringLiteral("Move failed or cancelled"), true);
            });
        return;
    }

    auto* job = KIO::move(toUrls(sources), paths::toUrl(destinationDir), KIO::HideProgressInfo);
    QSet<QUrl> top;
    for (const QString& s : sources)
        top.insert(normalized(paths::toUrl(s)));
    auto done = std::make_shared<QList<QPair<QString, QString>>>();
    connect(job, &KIO::CopyJob::copyingDone, this, [done, top](KIO::Job*, const QUrl& from, const QUrl& to) {
        if (top.contains(normalized(from)))
            done->append({ paths::fromUrl(from), paths::fromUrl(to) });
    });
    track(job, QStringLiteral("Moving files..."), [this, done, destinationDir, replay](KJob* j) {
        if (!done->isEmpty()) {
            UndoAction action { UndoAction::Move };
            for (const auto& [from, to] : std::as_const(*done)) {
                action.sources.append(from);
                action.dests.append(to);
            }
            action.targetDir = destinationDir;
            recordUndo(action, replay);
        }
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Move failed")));
        else
            finished(true, QStringLiteral("Move completed"), true);
    });
}

// ---- Delete / trash ----

void FileOperations::deleteFiles(const QStringList& list, bool permanent) {
    if (list.isEmpty())
        return;
    if (!permanent) {
        trashImpl(list, Replay::None);
        return;
    }
    auto* job = KIO::del(toUrls(list), KIO::HideProgressInfo);
    track(job, QStringLiteral("Deleting files..."), [this](KJob* j) {
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Failed to delete some files")));
        else
            finished(true, QStringLiteral("Deleted files"));
    });
}

void FileOperations::deletePermanently(const QStringList& list) {
    deleteFiles(list, true);
}

void FileOperations::moveToTrash(const QStringList& list) {
    trashImpl(list, Replay::None);
}

void FileOperations::trashImpl(const QStringList& list, Replay replay) {
    QStringList existing;
    for (const QString& p : list) {
        if (entryExists(p))
            existing.append(paths::isRemote(p) ? p : paths::cleanPath(p));
    }
    if (existing.isEmpty())
        return;
    auto* job = KIO::trash(toUrls(existing), KIO::HideProgressInfo);
    track(job, QStringLiteral("Moving to trash..."), [this, job, existing, replay](KJob* j) {
        // The trash worker reports where each item went as trashURL-<path>.
        UndoAction action { UndoAction::MoveToTrash };
        const KIO::MetaData meta = job->metaData();
        for (const QString& p : existing) {
            const QString trashUrl = meta.value(QStringLiteral("trashURL-") + paths::toUrl(p).path());
            if (trashUrl.isEmpty())
                continue;
            action.sources.append(p);
            action.trashUrls.append(QUrl(trashUrl));
        }
        if (!action.trashUrls.isEmpty())
            recordUndo(action, replay);
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Failed to trash some items")));
        else
            finished(true, QStringLiteral("Moved to trash"));
    });
}

void FileOperations::restoreFromTrash(const QString& path) {
    const QUrl url = paths::toUrl(path);
    if (url.scheme() != QLatin1String("trash")) {
        finished(false, QStringLiteral("Restore failed: %1 is not in the trash").arg(paths::fileName(path)));
        return;
    }
    auto* job = KIO::restoreFromTrash({ url }, KIO::HideProgressInfo);
    const QString name = url.fileName().section(QLatin1Char('-'), 1);
    track(job, QStringLiteral("Restoring..."), [this, name](KJob* j) {
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Restore failed")));
        else
            finished(true, QStringLiteral("Restored %1").arg(name));
    });
}

void FileOperations::removeFromRecent(const QStringList& list) {
    if (list.isEmpty())
        return;
    for (const QString& p : list)
        recent::forget(p);
    finished(true, list.size() == 1 ? QStringLiteral("Removed one item from Recent") : QStringLiteral("Removed %1 items from Recent").arg(list.size()));
}

void FileOperations::emptyTrash() {
    auto* job = KIO::emptyTrash();
    track(job, QStringLiteral("Emptying trash..."), [this](KJob* j) {
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Failed to empty some trash items")));
        else
            finished(true, QStringLiteral("Trash emptied"));
    });
}

// ---- Rename / create ----

void FileOperations::renameFile(const QString& oldPath, const QString& newName) {
    if (newName.isEmpty() || newName.contains(QLatin1Char('/'))) {
        finished(false, QStringLiteral("Rename failed: %1 is not a valid name").arg(newName));
        return;
    }
    const QString newPath = childOf(paths::parent(oldPath), newName);
    auto* job = KIO::rename(paths::toUrl(oldPath), paths::toUrl(newPath), KIO::HideProgressInfo);
    track(job, QStringLiteral("Renaming..."), [this, oldPath, newPath, newName](KJob* j) {
        if (j->error())
            return finished(false, jobError(j, QStringLiteral("Rename failed")));
        UndoAction action { UndoAction::Rename };
        action.oldPath = oldPath;
        action.newPath = newPath;
        action.name = newName;
        recordUndo(action, Replay::None);
        finished(true, QStringLiteral("Renamed successfully"));
    });
}

void FileOperations::bulkRename(const QStringList& list, const QStringList& newNames) {
    if (list.isEmpty() || list.size() != newNames.size()) {
        finished(false, QStringLiteral("Rename failed"));
        return;
    }
    if (!allLocal(list, QString())) {
        finished(false, QStringLiteral("Rename failed: bulk rename works on local files only"));
        return;
    }
    QStringList sources;
    QStringList targets;
    for (qsizetype i = 0; i < list.size(); ++i) {
        const QString& path = list.at(i);
        const QString name = newNames.at(i).trimmed();
        if (!entryExists(path))
            return finished(false, QStringLiteral("Rename failed: %1 no longer exists").arg(paths::fileName(path)));
        if (name.isEmpty() || name.contains(QLatin1Char('/')))
            return finished(false, QStringLiteral("Rename failed: %1 is not a valid name").arg(name));
        const QString abs = paths::cleanPath(path);
        const QString target = paths::parent(abs) + QLatin1Char('/') + name;
        if (target == abs)
            continue;
        if (targets.contains(target))
            return finished(false, QStringLiteral("Rename failed: %1 would be used twice").arg(name));
        sources.append(abs);
        targets.append(target);
    }
    if (sources.isEmpty())
        return finished(true, QStringLiteral("Nothing to rename"));
    for (const QString& target : std::as_const(targets)) {
        if (entryExists(target) && !sources.contains(target))
            return finished(false, QStringLiteral("Rename failed: %1 already exists").arg(paths::fileName(target)));
    }
    // Stage through temporary names so swaps (a -> b, b -> a) work.
    QStringList staged;
    for (qsizetype i = 0; i < sources.size(); ++i) {
        QString temp;
        for (int n = 0;; ++n) {
            temp = targets.at(i) + QStringLiteral(".atlas-rename-%1").arg(n);
            if (!entryExists(temp))
                break;
        }
        if (!QFile::rename(sources.at(i), temp)) {
            for (qsizetype j = staged.size() - 1; j >= 0; --j)
                QFile::rename(staged.at(j), sources.at(j));
            return finished(false, QStringLiteral("Rename failed: could not rename %1").arg(paths::fileName(sources.at(i))));
        }
        staged.append(temp);
    }
    for (qsizetype i = 0; i < staged.size(); ++i) {
        if (QFile::rename(staged.at(i), targets.at(i)))
            continue;
        for (qsizetype j = i - 1; j >= 0; --j)
            QFile::rename(targets.at(j), staged.at(j));
        for (qsizetype j = staged.size() - 1; j >= 0; --j)
            QFile::rename(staged.at(j), sources.at(j));
        return finished(false, QStringLiteral("Rename failed: could not rename %1").arg(paths::fileName(sources.at(i))));
    }
    UndoAction action { UndoAction::BulkRename };
    action.sources = sources;
    action.dests = targets;
    recordUndo(action, Replay::None);
    finished(true, sources.size() == 1 ? QStringLiteral("Renamed 1 item") : QStringLiteral("Renamed %1 items").arg(sources.size()));
}

void FileOperations::createDirectory(const QString& parentDir, const QString& name) {
    createDirectoryImpl(parentDir, name, Replay::None);
}

void FileOperations::createDirectoryImpl(const QString& parentDir, const QString& name, Replay replay) {
    if (name.isEmpty() || name.contains(QLatin1Char('/'))) {
        finished(false, QStringLiteral("Failed to create folder: invalid name"));
        return;
    }
    const QString newPath = childOf(parentDir, name);
    auto* job = KIO::mkdir(paths::toUrl(newPath));
    track(job, QStringLiteral("Creating folder..."), [this, parentDir, name, newPath, replay](KJob* j) {
        if (j->error())
            return finished(false, jobError(j, QStringLiteral("Failed to create folder")));
        UndoAction action { UndoAction::CreateDirectory };
        action.parentDir = parentDir;
        action.name = name;
        action.newPath = newPath;
        recordUndo(action, replay);
        finished(true, QStringLiteral("Folder created"));
    });
}

void FileOperations::createFile(const QString& parentDir, const QString& name, const QString& content) {
    createFileImpl(parentDir, name, content, Replay::None);
}

void FileOperations::createFileImpl(const QString& parentDir, const QString& name, const QString& content, Replay replay) {
    if (name.isEmpty() || name.contains(QLatin1Char('/'))) {
        finished(false, QStringLiteral("Failed to create file: invalid name"));
        return;
    }
    const QString filePath = childOf(parentDir, name);
    auto* job = KIO::storedPut(content.toUtf8(), paths::toUrl(filePath), -1, KIO::HideProgressInfo);
    track(job, QStringLiteral("Creating file..."), [this, parentDir, name, content, filePath, replay](KJob* j) {
        if (j->error())
            return finished(false, jobError(j, QStringLiteral("Failed to create file")));
        UndoAction action { UndoAction::CreateFile };
        action.parentDir = parentDir;
        action.name = name;
        action.content = content;
        action.newPath = filePath;
        recordUndo(action, replay);
        finished(true, QStringLiteral("File created"));
    });
}

void FileOperations::createFromTemplate(const QString& templatePath, const QString& parentDir, const QString& name) {
    const QString trimmed = name.trimmed();
    if (templatePath.isEmpty() || parentDir.isEmpty() || trimmed.isEmpty() || trimmed.contains(QLatin1Char('/'))) {
        finished(false, QStringLiteral("Invalid name"));
        return;
    }
    if (!QFileInfo::exists(templatePath)) {
        finished(false, QStringLiteral("Template no longer exists"));
        return;
    }
    const QString destination = childOf(parentDir, trimmed);
    if (!paths::isRemote(destination) && entryExists(destination)) {
        finished(false, QStringLiteral("%1 already exists").arg(trimmed));
        return;
    }
    auto* job = KIO::copyAs(QUrl::fromLocalFile(templatePath), paths::toUrl(destination), KIO::HideProgressInfo);
    track(job, QStringLiteral("Creating %1...").arg(trimmed), [this, destination, parentDir, trimmed](KJob* j) {
        if (j->error())
            return finished(false, jobError(j, QStringLiteral("Could not create %1").arg(trimmed)));
        // Templates are often read-only; the new file shouldn't be.
        if (!paths::isRemote(destination))
            QFile::setPermissions(destination, QFile::permissions(destination) | QFileDevice::WriteOwner);
        UndoAction action { UndoAction::CreateFile };
        action.newPath = destination;
        action.parentDir = parentDir;
        action.name = trimmed;
        recordUndo(action, Replay::None);
        finished(true, QStringLiteral("Created %1").arg(trimmed));
    });
}

void FileOperations::createSymlink(const QString& target, const QString& linkPath) {
    auto* job = KIO::symlink(target, paths::toUrl(linkPath), KIO::HideProgressInfo);
    track(job, QStringLiteral("Creating link..."), [this](KJob* j) {
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Failed to create link")));
        else
            finished(true, QStringLiteral("Link created"));
    });
}

void FileOperations::pasteAsSymlink(const QString& destinationDir) {
    syncFromSystemClipboard();
    if (m_clipboardFiles.isEmpty() || destinationDir.isEmpty())
        return;
    auto* job = KIO::link(toUrls(m_clipboardFiles), paths::toUrl(destinationDir), KIO::HideProgressInfo);
    job->setAutoRename(true);
    track(job, QStringLiteral("Creating links..."), [this](KJob* j) {
        if (j->error())
            finished(false, jobError(j, QStringLiteral("Failed to create some symlinks")));
        else
            finished(true, QStringLiteral("Created symlink(s)"));
    });
}

// ---- Drag ----

void FileOperations::startNativeDrag(const QStringList& filePaths, int cardWidth, int cardHeight, int iconSize) {
    if (filePaths.isEmpty() || m_dragInFlight)
        return;
    m_activeDragFiles = filePaths;
    m_dragInFlight = true;
    Q_EMIT activeDragFilesChanged();
    native::startNativeDrag(filePaths, cardWidth, cardHeight, iconSize, [this] {
        m_dragInFlight = false;
        m_activeDragFiles.clear();
        Q_EMIT activeDragFilesChanged();
    });
}

} // namespace atlas
