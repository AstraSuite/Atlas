#pragma once

// FileOperations: copy, move, trash, delete, rename, create, archives and the
// file clipboard, on KIO jobs. Keeps its own undo/redo stack (KIO's undo
// manager has no redo) and the rsync / custom-command transfer engines.

#include "services/operationprogress.hpp"
#include "util/singleton.hpp"

#include <QList>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>
#include <functional>

class KJob;
class QProcess;

namespace atlas {

class FileOperations : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(FileOperations)

    Q_PROPERTY(atlas::OperationProgress* progress READ progress CONSTANT)
    Q_PROPERTY(QStringList clipboardFiles READ clipboardFiles NOTIFY clipboardChanged)
    Q_PROPERTY(bool isCutOperation READ isCutOperation NOTIFY clipboardChanged)
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStackChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStackChanged)
    Q_PROPERTY(QStringList activeDragFiles READ activeDragFiles NOTIFY activeDragFilesChanged)
    Q_PROPERTY(QVariantList completedTasks READ completedTasks NOTIFY completedTasksChanged)
    Q_PROPERTY(QString clipboardImageData READ clipboardImageData NOTIFY clipboardChanged)
    // 0: KIO, 1: rsync, 2: custom command (%F sources, %d destination).
    Q_PROPERTY(int transferEngine READ transferEngine WRITE setTransferEngine NOTIFY transferEngineChanged)
    Q_PROPERTY(QString customCommand READ customCommand WRITE setCustomCommand NOTIFY customCommandChanged)

public:
    [[nodiscard]] OperationProgress* progress() const { return OperationProgress::instance(); }
    [[nodiscard]] QStringList clipboardFiles() const { return m_clipboardFiles; }
    [[nodiscard]] bool isCutOperation() const { return m_isCut; }
    [[nodiscard]] bool canPaste() const { return !m_clipboardFiles.isEmpty() || !m_clipboardImageData.isEmpty(); }
    [[nodiscard]] bool canUndo() const { return !m_undoStack.isEmpty(); }
    [[nodiscard]] bool canRedo() const { return !m_redoStack.isEmpty(); }
    [[nodiscard]] QStringList activeDragFiles() const { return m_activeDragFiles; }
    [[nodiscard]] QVariantList completedTasks() const;
    [[nodiscard]] QString clipboardImageData() const { return m_clipboardImageData; }
    [[nodiscard]] int transferEngine() const { return m_transferEngine; }
    void setTransferEngine(int engine);
    [[nodiscard]] QString customCommand() const { return m_customCommand; }
    void setCustomCommand(const QString& command);

    Q_INVOKABLE void addCompletedTask(bool success, const QString& message, const QString& url = {});
    Q_INVOKABLE void clearCompletedTasks();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    Q_INVOKABLE bool isPathCut(const QString& path) const;
    Q_INVOKABLE void copyToClipboard(const QStringList& paths);
    Q_INVOKABLE void cutToClipboard(const QStringList& paths);
    Q_INVOKABLE void copyPaths(const QStringList& paths);
    Q_INVOKABLE void cutPaths(const QStringList& paths);
    Q_INVOKABLE void clearClipboard();
    Q_INVOKABLE void paste(const QString& destinationDir);
    Q_INVOKABLE QString pasteImage(const QString& destinationDir);
    Q_INVOKABLE void copyTextToClipboard(const QString& text) const;

    Q_INVOKABLE void extractArchive(const QString& archivePath, const QString& destinationDir = {});
    Q_INVOKABLE void createArchive(const QStringList& sourcePaths, const QString& destinationFile, const QString& format);
    Q_INVOKABLE void uploadToCatbox(const QStringList& paths);
    Q_INVOKABLE void uploadToLitterbox(const QStringList& paths, const QString& time = QStringLiteral("24h"));

    Q_INVOKABLE void copyFiles(const QStringList& sources, const QString& destinationDir);
    Q_INVOKABLE void moveFiles(const QStringList& sources, const QString& destinationDir);
    Q_INVOKABLE void deleteFiles(const QStringList& paths, bool permanent);
    Q_INVOKABLE void deletePermanently(const QStringList& paths);
    Q_INVOKABLE void moveToTrash(const QStringList& paths);
    // path: a trashed item's trash:/ location.
    Q_INVOKABLE void restoreFromTrash(const QString& path);
    Q_INVOKABLE void removeFromRecent(const QStringList& paths);
    Q_INVOKABLE void emptyTrash();
    Q_INVOKABLE void renameFile(const QString& oldPath, const QString& newName);
    Q_INVOKABLE void bulkRename(const QStringList& paths, const QStringList& newNames);
    Q_INVOKABLE void createDirectory(const QString& parentDir, const QString& name);
    Q_INVOKABLE void createFile(const QString& parentDir, const QString& name, const QString& content = {});
    Q_INVOKABLE void createFromTemplate(const QString& templatePath, const QString& parentDir, const QString& name);
    Q_INVOKABLE void duplicateFile(const QString& path);
    Q_INVOKABLE void createSymlink(const QString& target, const QString& linkPath);
    Q_INVOKABLE void pasteAsSymlink(const QString& destinationDir);
    Q_INVOKABLE void cancelOperation();
    Q_INVOKABLE void startNativeDrag(const QStringList& filePaths, int cardWidth, int cardHeight, int iconSize);

Q_SIGNALS:
    void clipboardChanged();
    void activeDragFilesChanged();
    void transferEngineChanged();
    void customCommandChanged();
    void undoStackChanged();
    void operationFinished(bool success, const QString& message);
    void completedTasksChanged();

private:
    enum class Replay { None, Undo, Redo };
    struct UndoAction {
        enum Kind { Rename, CreateDirectory, CreateFile, Move, Copy, BulkRename, MoveToTrash } kind;
        QString oldPath;
        QString newPath;
        QString parentDir;
        QString name;
        QString content;
        QString targetDir;
        QStringList sources;
        QStringList dests;
        QList<QUrl> trashUrls;
    };

    FileOperations();
    void syncFromSystemClipboard();
    void setClipboard(const QStringList& paths, bool cut);
    void finished(bool success, const QString& message, bool log = false);
    void recordUndo(const UndoAction& action, Replay replay);
    void pushRedo(const UndoAction& action);

    // Runs job with the shared progress, then done(job) once it ends.
    void track(KJob* job, const QString& status, std::function<void(KJob*)> done);
    // Runs a program with the shared progress, then done(ok).
    void runProcess(const QString& program, const QStringList& args, const QString& workingDir, const QString& status,
        std::function<void(bool)> done);

    void copyImpl(const QStringList& sources, const QString& destinationDir, Replay replay);
    void moveImpl(const QStringList& sources, const QString& destinationDir, Replay replay);
    void trashImpl(const QStringList& paths, Replay replay);
    void createDirectoryImpl(const QString& parentDir, const QString& name, Replay replay);
    void createFileImpl(const QString& parentDir, const QString& name, const QString& content, Replay replay);

    QStringList m_clipboardFiles;
    bool m_isCut = false;
    QString m_clipboardImageData;
    QStringList m_activeDragFiles;
    bool m_dragInFlight = false;
    QList<UndoAction> m_undoStack;
    QList<UndoAction> m_redoStack;
    int m_transferEngine = 0;
    QString m_customCommand;
    QList<QPointer<KJob>> m_jobs;
    QList<QPointer<QProcess>> m_processes;
};

} // namespace atlas
