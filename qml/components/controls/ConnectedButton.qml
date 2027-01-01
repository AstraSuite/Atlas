// One button of a connected group: caelestia's IconTextButton in a ButtonRow,
// with full outer ends and small inner corners that round out when checked,
// as Material 3 Expressive's connected button groups do.

import QtQuick
import atlas
import "../"

IconTextButton {
    id: root

    property bool first
    property bool last
    readonly property real full: height / 2
    property real innerRadius: internalChecked ? full : pressed ? Tokens.rounding.extraSmall : Tokens.rounding.small

    Behavior on innerRadius {
        Anim {
            type: Anim.FastSpatial
        }
    }

    type: IconTextButton.Tonal
    isRound: false
    topLeftRadius: first ? full : innerRadius
    bottomLeftRadius: first ? full : innerRadius
    topRightRadius: last ? full : innerRadius
    bottomRightRadius: last ? full : innerRadius
    iconLabel.visible: icon.length > 0
    label.visible: text.length > 0
}
