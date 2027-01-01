// A button in a ButtonGroup: a ConnectedButton that stretches to share the
// group's width. `checked` is controlled by the caller.

import QtQuick
import atlas

ConnectedButton {
    fillWidth: true
    internalChecked: checked
}
