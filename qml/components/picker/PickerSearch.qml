// Adapted from caelestia-shell (30089ef7, components/filedialog/FooterSearch.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick

StyledTextField {
    id: root

    required property PickerState dState

    function selectName(name: string): void {
        text = name;
        const idx = name.indexOf(".");
        // >0 to fully select hidden files
        select(0, idx > 0 ? idx : length);
    }

    implicitWidth: Math.max(400, parent.width * 0.7)
    radius: Tokens.rounding.small
    verticalPadding: Tokens.padding.small
    placeholderText: dState.save ? qsTr("Save as") : dState.searchSubfolders ? qsTr("Search this folder and its subfolders") : qsTr("Search")
    persistentSelection: true

    Keys.onUpPressed: event => {
        if (event.modifiers & Qt.ShiftModifier)
            moveCursorSelection(0);
        else
            cursorPosition = 0;
    }
    Keys.onDownPressed: event => {
        if (event.modifiers & Qt.ShiftModifier)
            moveCursorSelection(length);
        else
            cursorPosition = length;
    }
    Keys.onLeftPressed: event => {
        if (cursorPosition > 0)
            event.accepted = false;
        else if (!(event.modifiers & Qt.ShiftModifier))
            deselect();
    }
    Keys.onRightPressed: event => {
        if (cursorPosition < length)
            event.accepted = false;
        else if (!(event.modifiers & Qt.ShiftModifier))
            deselect();
    }

    Binding {
        target: root.dState
        property: "search"
        value: root.text
    }

    Connections {
        function onSelectedPathChanged(): void {
            if (!root.dState.save)
                return;

            const s = root.dState.selectedPath;
            if (s && !s.isDir)
                root.selectName(s.name);
        }

        function onNameRequested(name: string): void {
            root.selectName(name);
            root.forceActiveFocus();
        }

        target: root.dState
    }
}
