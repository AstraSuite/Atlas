#include "process.hpp"

#include <KConfigGroup>
#include <KSharedConfig>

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

QString terminal() {
    const QString env = qEnvironmentVariable("TERMINAL");
    if (!env.isEmpty())
        return env;
    const QString kde = KConfigGroup(KSharedConfig::openConfig(QStringLiteral("kdeglobals")), QStringLiteral("General"))
                            .readPathEntry(QStringLiteral("TerminalApplication"), QString());
    if (!kde.isEmpty() && !find(kde.section(QLatin1Char(' '), 0, 0)).isEmpty())
        return kde;
    for (const char* candidate : { "foot", "kitty", "alacritty", "ghostty", "wezterm", "konsole", "gnome-terminal", "xterm" }) {
        if (!find(QLatin1String(candidate)).isEmpty())
            return QLatin1String(candidate);
    }
    return QStringLiteral("xterm");
}

bool spawn(const QString& program, const QStringList& args, const QString& workingDir, const QList<QPair<QString, QString>>& env) {
    QProcess process;
    process.setProgram(program);
    process.setArguments(args);
    if (!workingDir.isEmpty())
        process.setWorkingDirectory(workingDir);
    if (!env.isEmpty()) {
        QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
        for (const auto& [key, value] : env)
            environment.insert(key, value);
        process.setProcessEnvironment(environment);
    }
    process.setStandardInputFile(QProcess::nullDevice());
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());
    return process.startDetached();
}

QString shellQuote(const QString& value) {
    QString escaped = value;
    escaped.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return QLatin1Char('\'') + escaped + QLatin1Char('\'');
}

} // namespace atlas::process
