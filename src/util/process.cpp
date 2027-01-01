#include "process.hpp"

#include <QProcess>
#include <QStandardPaths>

namespace atlas::process {

Result run(const QString& program, const QStringList& args, int timeoutMs, const QString& workingDir) {
    QProcess proc;
    if (!workingDir.isEmpty())
        proc.setWorkingDirectory(workingDir);
    proc.setStandardInputFile(QProcess::nullDevice());
    proc.start(program, args);
    Result result;
    if (!proc.waitForStarted(5000))
        return result;
    result.started = true;
    if (!proc.waitForFinished(timeoutMs)) {
        proc.kill();
        proc.waitForFinished(1000);
        return result;
    }
    result.exitCode = proc.exitStatus() == QProcess::NormalExit ? proc.exitCode() : -1;
    result.out = QString::fromUtf8(proc.readAllStandardOutput());
    result.err = QString::fromUtf8(proc.readAllStandardError());
    return result;
}

QString find(const QString& program) {
    return QStandardPaths::findExecutable(program);
}

} // namespace atlas::process
