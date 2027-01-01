// Adapted from caelestia-shell (30089ef7, components/controls/TextFieldBase.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick
import QtQuick.Templates
import atlas
import ".."

TextField {
    id: root

    readonly property alias cursor: cursor

    implicitWidth: contentWidth + leftPadding + rightPadding
    implicitHeight: contentHeight + topPadding + bottomPadding

    color: Colours.palette.m3onSurface
    placeholderTextColor: Colours.palette.m3onSurfaceVariant // No anim cause placeholder is custom
    selectionColor: Qt.alpha(Colours.palette.m3primary, 0.4)
    selectedTextColor: color

    font: Tokens.font.body.small
    renderType: echoMode === TextField.Password ? TextField.QtRendering : TextField.NativeRendering
    cursorVisible: !readOnly
    verticalAlignment: TextInput.AlignVCenter

    cursorDelegate: Item {}

    Behavior on color {
        CAnim {}
    }

    Behavior on selectionColor {
        CAnim {}
    }

    TextCursor {
        id: cursor

        editor: root
    }
}
