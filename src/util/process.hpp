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

} // namespace atlas::process
