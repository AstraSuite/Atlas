// The terminal itself, drawn by QMLTermWidget. Loaded by URL from
// TerminalPanel, so a missing QMLTermWidget only fails this file.

import QtQuick
import QtQuick.Window
import QMLTermWidget
import atlas

Item {
    id: root

    // Where the shell starts, and what it is (EmbeddedTerminal.shellProgram).
    property string directory
    property string program
    property var programArgs: []
    // Whether it's a shell that understands the cd following the files.
    property bool followsFolders: true
    // Matches the file view's background, which shows through the frame.
    property color background
    // Written by EmbeddedTerminal before this is made.
    property string colorScheme: "atlas"
    // Whether keys go to the terminal; the window's focus item, so it holds
    // while the window is briefly inactive too.
    readonly property bool terminalFocused: Window.activeFocusItem === term

    // The shell exited (exit, Ctrl+D).
    signal finished

    function focusTerminal(): void {
        term.forceActiveFocus();
    }

    // Moves the shell to path, unless a program is running in it.
    function goTo(path: string): void {
        if (root.followsFolders && path.length > 0 && !session.hasActiveProcess)
            session.sendText(EmbeddedTerminal.cdInput(path));
    }

    QMLTermWidget {
        id: term

        anchors.fill: parent
        anchors.leftMargin: Tokens.padding.large
        anchors.rightMargin: Tokens.padding.medium
        anchors.topMargin: Tokens.padding.medium
        anchors.bottomMargin: Tokens.padding.small

        font.family: Tokens.font.mono.medium.family
        font.pointSize: Tokens.font.mono.medium.pointSize
        colorScheme: root.colorScheme
        antialiasText: true
        blinkingCursor: true
        enableBold: true

        session: QMLTermSession {
            id: session

            initialWorkingDirectory: root.directory
            shellProgram: root.program
            shellProgramArgs: root.programArgs
            onFinished: root.finished()
        }

        Component.onCompleted: {
            session.startShellProgram();
            forceActiveFocus();
        }

        // Copy and paste the way terminals do, since Ctrl+C belongs to the shell.
        Shortcut {
            sequence: "Ctrl+Shift+C"
            enabled: term.activeFocus
            onActivated: term.copyClipboard()
        }

        Shortcut {
            sequence: "Ctrl+Shift+V"
            enabled: term.activeFocus
            onActivated: term.pasteClipboard()
        }
    }

    // A thin scrollbar that shows while the output scrolls.
    QMLTermScrollbar {
        id: scrollbar

        terminal: term
        width: 4
        anchors.rightMargin: Tokens.padding.extraSmall

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: Colours.palette.m3outline
        }
    }
}
