// Adapted from caelestia-shell (30089ef7, components/filedialog/FooterSearch.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.
//
// Type-to-filter search under the file view. Atlas keeps the filter while
// the results have focus (Enter and the arrows hand the keyboard to them),
// and drops it when the folder changes.
//
// With nameEntry set it names a file instead (the file chooser's Save as):
// Enter submits, and the text stays when the keyboard goes back to the files.

import QtQuick

StyledTextField {
    id: root

    // Where Enter and the arrows send the keyboard: the split view container.
    property Item results
    property bool nameEntry: false

    signal submitted

    function open(initial: string): void {
        if (initial)
            text += initial;
        forceActiveFocus();
        cursorPosition = length;
    }

    function close(): void {
        if (!nameEntry)
            clear();
        focusResults();
    }

    function focusResults(): void {
        if (results)
            results.focusActiveView();
    }

    implicitWidth: Math.max(Tokens.sizes.fileDialog.minSearchWidth, parent.width * 0.7)
    radius: Tokens.rounding.small
    verticalPadding: Tokens.padding.small
    placeholderText: qsTr("Search")
    persistentSelection: true

    Keys.onReturnPressed: {
        if (nameEntry)
            submitted();
        else if (results)
            results.selectFirstResult();
    }
    Keys.onEnterPressed: {
        if (nameEntry)
            submitted();
        else if (results)
            results.selectFirstResult();
    }
    Keys.onDownPressed: {
        if (results)
            results.stepSelection(1);
    }
    Keys.onUpPressed: {
        if (results)
            results.stepSelection(-1);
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
    Keys.onEscapePressed: close()

    onTextChanged: {
        if (!nameEntry && !text && activeFocus)
            focusResults();
    }

    // The filter belongs to the folder it was typed in.
    Connections {
        target: TabManager
        function onCurrentIndexChanged() {
            if (!root.nameEntry)
                root.clear();
        }
    }

    Connections {
        target: TabManager.currentTab
        function onCurrentPathChanged() {
            root.clear();
        }
        function onSplitPathChanged() {
            root.clear();
        }
    }
}
