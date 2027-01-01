#pragma once

// Blocking process helpers, for worker threads and quick probes.

#include <QString>
#include <QStringList>

namespace atlas::process {

struct Result {
    bool started = false;
    int exitCode = -1;
    QString out;
    QString err;
    [[nodiscard]] bool ok() const { return started && exitCode == 0; }
};

// Runs program with args and waits up to timeoutMs (-1: no limit).
Result run(const QString& program, const QStringList& args, int timeoutMs = -1, const QString& workingDir = {});

// The full path of program on PATH, or empty.
QString find(const QString& program);

// The terminal emulator to use: $TERMINAL, then KDE's TerminalApplication,
// then the first of a few common ones that is installed.
QString terminal();

// True when KDE's own terminal setting should be used: no $TERMINAL, and a
// TerminalService or TerminalApplication set in kdeglobals.
bool useKdeTerminal();

// Opens a terminal in workingDir, running command (already split) if given:
// through KTerminalLauncherJob when useKdeTerminal(), else terminal() -e.
void openTerminal(const QString& workingDir, const QStringList& command = {});

// Starts program detached, with extra environment variables.
bool spawn(const QString& program, const QStringList& args, const QString& workingDir = {},
    const QList<QPair<QString, QString>>& env = {});

// 'value', safe inside a /bin/sh command line.
QString shellQuote(const QString& value);

} // namespace atlas::process
