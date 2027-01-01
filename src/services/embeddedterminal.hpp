#pragma once

// EmbeddedTerminal: support for the terminal panel, which QMLTermWidget
// draws when it is installed (it is optional). Writes a colour scheme from
// Atlas's palette for it, and the keystrokes that move its shell to a folder
// safely.

#include "util/singleton.hpp"

#include <QColor>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace atlas {

class EmbeddedTerminal : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(EmbeddedTerminal)

    Q_PROPERTY(bool available READ available CONSTANT)
    // What the panel runs: a shell ("fish", "zsh -l") or any command line
    // ("tmux new -A -s atlas"); empty for $SHELL. Used by the next shell
    // the panel starts.
    Q_PROPERTY(QString shellCommand READ shellCommand WRITE setShellCommand NOTIFY shellCommandChanged)
    // The shell used when shellCommand is empty, to show as the hint.
    Q_PROPERTY(QString defaultShell READ defaultShell CONSTANT)

public:
    // Points QMLTermWidget at Atlas's colour-scheme folder. Call before the
    // QML engine starts.
    static void setupEnvironment();

    // Whether the QMLTermWidget QML module is installed.
    [[nodiscard]] bool available() const;
    [[nodiscard]] QString shellCommand() const { return m_shellCommand; }
    void setShellCommand(const QString& command);
    [[nodiscard]] QString defaultShell() const;

    // shellCommand as the program and its arguments to start. A plain
    // command line is split like a shell would; one with shell syntax
    // (;, &&, pipes, $vars) runs through sh -c.
    Q_INVOKABLE QStringList shellProgram() const;
    // Whether program (from shellProgram) is a POSIX-style shell or fish,
    // which understand the cd that follows the file view. Anything else,
    // like tmux or btop, is left alone.
    Q_INVOKABLE bool followsFolders(const QString& program) const;

    // Writes the "atlas" colour scheme from the palette, on background, and
    // returns its name. Call after QMLTermWidget's plugin has loaded (it
    // resets COLORSCHEMES_DIR then) and before the first terminal is made:
    // schemes are read once, so later calls only matter after a restart.
    Q_INVOKABLE QString prepareColorScheme(const QColor& background) const;

    // What to type into an idle shell to move it to path: clear the line,
    // then cd to the path, quoted, with a leading space to keep it out of
    // the history where the shell allows.
    Q_INVOKABLE QString cdInput(const QString& path) const;

Q_SIGNALS:
    void shellCommandChanged();

private:
    EmbeddedTerminal();

    QString m_shellCommand;
};

} // namespace atlas
