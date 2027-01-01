// Runs hostile file names through execline::expand and the real /bin/sh, and
// checks what the command received. Nothing may run but the command itself.

#include "util/execline.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <cstdio>

using namespace atlas;

namespace {

int failures = 0;

// Prints each argument it gets, NUL-terminated.
const char* kGot = "#!/bin/sh\nprintf '%s\\0' \"$@\"\n";

QStringList run(const QString& cmd, const QTemporaryDir& dir) {
    QProcess proc;
    proc.setWorkingDirectory(dir.path());
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("PATH"), dir.path() + QStringLiteral(":") + env.value(QStringLiteral("PATH")));
    proc.setProcessEnvironment(env);
    proc.start(QStringLiteral("/bin/sh"), { QStringLiteral("-c"), cmd });
    proc.waitForFinished();
    QStringList args = QString::fromUtf8(proc.readAllStandardOutput()).split(QChar(u'\0'));
    if (!args.isEmpty())
        args.removeLast();
    return args;
}

void check(const QString& line, const QString& name, const QString& other, const QStringList& expected, const QTemporaryDir& dir) {
    const QString cmd = execline::expand(line,
        {
            { QLatin1Char('f'), { name } },
            { QLatin1Char('F'), { name, other } },
            { QLatin1Char('d'), { QStringLiteral("/dest dir") } },
            { QLatin1Char('n'), { name } },
        });
    const QStringList got = run(cmd, dir);
    const bool pwned = QFile::exists(dir.filePath(QStringLiteral("pwned")));
    if (got != expected || pwned) {
        ++failures;
        std::fprintf(stderr, "FAIL  line: %s\n      name: %s\n      cmd:  %s\n      want: [%s]\n      got:  [%s]%s\n\n", qPrintable(line),
            qPrintable(name), qPrintable(cmd), qPrintable(expected.join(QStringLiteral("|"))), qPrintable(got.join(QStringLiteral("|"))),
            pwned ? "\n      and a command from the name ran" : "");
        QFile::remove(dir.filePath(QStringLiteral("pwned")));
    }
}

// What ${f%.*} leaves of f.
QString stripExt(const QString& f) {
    const qsizetype dot = f.lastIndexOf(QLatin1Char('.'));
    return dot < 0 ? f : f.left(dot);
}

} // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    QFile got(dir.filePath(QStringLiteral("got")));
    if (!got.open(QIODevice::WriteOnly))
        return 2;
    got.write(kGot);
    got.close();
    got.setPermissions(got.permissions() | QFileDevice::ExeOwner);

    const QStringList names = {
        QStringLiteral("/x/%F;touch pwned;.png"),
        QStringLiteral("/x/%f"),
        QStringLiteral("/x/$(touch pwned)"),
        QStringLiteral("/x/`touch pwned`"),
        QStringLiteral("/x/';touch pwned;'"),
        QStringLiteral("/x/\";touch pwned;\""),
        QStringLiteral("/x/it's"),
        QStringLiteral("/x/a b  c"),
        QStringLiteral("/x/line\nbreak"),
        QStringLiteral("/x/back\\slash"),
        QStringLiteral("/x/$HOME"),
        QStringLiteral("/x/*"),
        QStringLiteral("/x/-n"),
        QStringLiteral("/x/ünïcødé ✓"),
        QStringLiteral("/x/%%d %d"),
        QStringLiteral("/x/\\\";touch pwned;#"),
    };
    const QString other = QStringLiteral("/y/second 'one'");

    for (const QString& name : names) {
        check(QStringLiteral("got %f"), name, other, { name }, dir);
        check(QStringLiteral("got %F"), name, other, { name, other }, dir);
        check(QStringLiteral("got \"%f\""), name, other, { name }, dir);
        check(QStringLiteral("got '%f'"), name, other, { name }, dir);
        check(QStringLiteral("got \"%F\""), name, other, { name, other }, dir);
        check(QStringLiteral("got \"before %f after\""), name, other, { QStringLiteral("before ") + name + QStringLiteral(" after") }, dir);
        check(QStringLiteral("got x%fy"), name, other, { QStringLiteral("x") + name + QStringLiteral("y") }, dir);
        check(QStringLiteral("got %F %d"), name, other, { name, other, QStringLiteral("/dest dir") }, dir);
        // Other % signs are the shell's: left alone.
        check(QStringLiteral("got %%f %f"), name, other, { QStringLiteral("%%f"), name }, dir);
        check(QStringLiteral("for f in %F; do got \"${f%.*}\"; done"), name, other, { stripExt(name), stripExt(other) }, dir);
        check(QStringLiteral("got %i%c%k%m%v%f"), name, other, { name }, dir);
        check(QStringLiteral("sh -c \"got %f\""), name, other, { name }, dir);
        check(QStringLiteral("sh -c 'got %F; got %d'"), name, other, { name, other, QStringLiteral("/dest dir") }, dir);
        check(QStringLiteral("sh -c \"got \\\"x\\\" %n\""), name, other, { QStringLiteral("x"), name }, dir);
    }

    std::printf("%s: %d failed\n", failures ? "FAIL" : "ok", failures);
    return failures ? 1 : 0;
}
