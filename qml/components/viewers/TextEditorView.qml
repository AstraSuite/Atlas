// A simple text editor for the embedded viewer: open, edit and save one
// file, on a surfaceContainer tile.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../"
import "../controls"
import atlas

ColumnLayout {
    id: root

    property string path
    property bool modified
    property bool readOnly
    property string error
    property bool wrap: true
    // Set by a failed save, cleared by the next edit or save.
    property string saveError

    function load(): void {
        const result = TextFiles.read(path);
        error = result.ok ? "" : result.error;
        readOnly = result.readOnly === true;
        editor.text = result.ok ? result.text : "";
        editor.cursorPosition = 0;
        modified = false;
        saveError = "";
    }

    function save(): bool {
        if (readOnly || !modified)
            return true;
        const failure = TextFiles.write(path, editor.text);
        saveError = failure;
        if (failure.length === 0)
            modified = false;
        return failure.length === 0;
    }

    function focusEditor(): void {
        editor.forceActiveFocus();
    }

    spacing: Tokens.spacing.small

    onPathChanged: load()

    // Toolbar
    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.spacing.small

        StyledText {
            Layout.fillWidth: true
            text: {
                const before = editor.text.substring(0, editor.cursorPosition);
                const line = before.split("\n").length;
                const col = editor.cursorPosition - before.lastIndexOf("\n");
                return qsTr("Ln %1, Col %2").arg(line).arg(col);
            }
            color: Colours.palette.m3outline
            font: Tokens.font.label.medium
        }

        StyledRect {
            visible: root.readOnly || root.modified || root.saveError.length > 0
            implicitWidth: statusLabel.implicitWidth + Tokens.padding.medium * 2
            implicitHeight: statusLabel.implicitHeight + Tokens.padding.extraSmall * 2
            radius: Tokens.rounding.full
            color: root.saveError.length > 0 ? Colours.palette.m3errorContainer : Colours.palette.m3secondaryContainer

            StyledText {
                id: statusLabel

                anchors.centerIn: parent
                text: root.saveError.length > 0 ? qsTr("Not saved: %1").arg(root.saveError) : root.readOnly ? qsTr("Read-only") : qsTr("Modified")
                color: root.saveError.length > 0 ? Colours.palette.m3onErrorContainer : Colours.palette.m3onSecondaryContainer
                font: Tokens.font.label.medium
            }
        }

        IconButton {
            type: IconButton.Tonal
            isToggle: true
            checked: root.wrap
            icon: "wrap_text"
            onClicked: root.wrap = !root.wrap

            StyledToolTip {
                text: qsTr("Wrap lines")
                visible: parent.hovered
            }
        }

        IconTextButton {
            type: ButtonBase.Filled
            icon: "save"
            text: qsTr("Save")
            disabled: root.readOnly || !root.modified
            onClicked: root.save()
        }
    }

    // The page
    StyledRect {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Tokens.rounding.large
        color: Colours.tPalette.m3surfaceContainer
        clip: true

        StyledText {
            anchors.centerIn: parent
            visible: root.error.length > 0
            text: root.error
            color: Colours.palette.m3error
        }

        Flickable {
            id: flick

            anchors.fill: parent
            anchors.margins: Tokens.padding.large
            visible: root.error.length === 0
            contentWidth: root.wrap ? width : Math.max(width, editor.implicitWidth)
            contentHeight: editor.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            ScrollBar.vertical: StyledScrollBar {
                flickable: flick
            }

            // Keeps the cursor in view while typing or moving it.
            function follow(r: rect): void {
                if (contentY >= r.y)
                    contentY = r.y;
                else if (contentY + height <= r.y + r.height)
                    contentY = r.y + r.height - height;
                if (contentX >= r.x)
                    contentX = r.x;
                else if (contentX + width <= r.x + r.width)
                    contentX = r.x + r.width - width;
            }

            TextEdit {
                id: editor

                width: root.wrap ? flick.width : Math.max(flick.width, implicitWidth)
                wrapMode: root.wrap ? TextEdit.Wrap : TextEdit.NoWrap
                readOnly: root.readOnly
                selectByMouse: true
                persistentSelection: true
                textFormat: TextEdit.PlainText
                font: Tokens.font.mono.medium
                color: Colours.palette.m3onSurface
                selectionColor: Colours.palette.m3primaryContainer
                selectedTextColor: Colours.palette.m3onPrimaryContainer
                tabStopDistance: fontMetrics.averageCharacterWidth * 4

                onCursorRectangleChanged: flick.follow(cursorRectangle)
                onTextChanged: {
                    if (activeFocus || root.modified) {
                        root.modified = true;
                        root.saveError = "";
                    }
                }

                Keys.onPressed: event => {
                    if (event.key === Qt.Key_S && (event.modifiers & Qt.ControlModifier)) {
                        root.save();
                        event.accepted = true;
                    }
                }

                FontMetrics {
                    id: fontMetrics

                    font: editor.font
                }
            }
        }
    }
}
