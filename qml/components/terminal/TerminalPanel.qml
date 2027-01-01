// The terminal panel under the file view: opens in the active folder,
// follows it while the shell is idle, and keeps app shortcuts out of the
// way while it has focus. Needs the optional QMLTermWidget module.

import QtCore
import QtQuick
import atlas

Item {
    id: root

    property bool open: false
    // The folder the file view shows; the terminal follows it while idle.
    property string directory
    property color background
    // Height the user dragged it to.
    property real panelHeight: 260
    // The strip of frame above it, which is also its resize handle.
    property real gap: 8
    readonly property bool terminalFocused: loader.item ? loader.item.terminalFocused : false

    function toggle(): void {
        open = !open;
    }

    function focusTerminal(): void {
        if (loader.item)
            loader.item.focusTerminal();
    }

    implicitHeight: open ? panelHeight : 0
    clip: true
    visible: implicitHeight > 0.5

    Behavior on implicitHeight {
        enabled: !dragArea.pressed
        Anim {
            type: Anim.DefaultSpatial
        }
    }

    onOpenChanged: {
        if (open && !loader.item) {
            // QMLTermWidget points COLORSCHEMES_DIR at its own folder as its
            // plugin loads, and reads schemes once, as the first terminal is
            // made: load the plugin, then write Atlas's scheme, then make it.
            Qt.createQmlObject("import QMLTermWidget\nimport QtQml\nQtObject {}", root, "pluginLoader").destroy();
            const scheme = EmbeddedTerminal.prepareColorScheme(background);
            // A new shell starts where the files are; set before it starts.
            const program = EmbeddedTerminal.shellProgram();
            loader.setSource(Qt.resolvedUrl("TerminalView.qml"), {
                program: program[0],
                programArgs: program.slice(1),
                // sh -c "…" runs a command, not a shell to cd in.
                followsFolders: !(program[0] === "/bin/sh" && program[1] === "-c") && EmbeddedTerminal.followsFolders(program[0]),
                directory: paths.isLocal(directory) ? directory : paths.home(),
                background: background,
                colorScheme: scheme
            });
        } else if (open) {
            focusTerminal();
        }
        if (!open)
            ShortcutManager.suspended = false;
    }

    onDirectoryChanged: {
        if (loader.item && paths.isLocal(directory))
            loader.item.goTo(directory);
    }

    onTerminalFocusedChanged: ShortcutManager.suspended = terminalFocused && open

    QtObject {
        id: paths

        function isLocal(path: string): bool {
            return path.startsWith("/");
        }

        function home(): string {
            return String(StandardPaths.writableLocation(StandardPaths.HomeLocation)).replace(/^file:\/\//, "");
        }
    }

    Loader {
        id: loader

        anchors.fill: parent
        anchors.topMargin: dragArea.height
    }

    Connections {
        target: loader.item
        ignoreUnknownSignals: true

        function onFinished() {
            // The shell exited: close, and start a fresh one next time.
            root.open = false;
            loader.source = "";
        }
    }

    // Drag the top edge to resize.
    MouseArea {
        id: dragArea

        property real pressY
        property real pressHeight

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: root.gap
        cursorShape: Qt.SizeVerCursor

        onPressed: mouse => {
            pressY = mapToItem(null, 0, mouse.y).y;
            pressHeight = root.panelHeight;
        }
        onPositionChanged: mouse => {
            if (!pressed)
                return;
            const y = mapToItem(null, 0, mouse.y).y;
            root.panelHeight = Math.max(120, Math.min(root.parent.height * 0.8, pressHeight + pressY - y));
        }
    }
}
