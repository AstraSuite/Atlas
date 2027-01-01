// A connected button group on caelestia's ButtonRow. Give it ButtonGroupItem
// children, or a model of values (plain strings, or objects with valueKey,
// labelKey and iconKey); the first and last items get the rounded ends.

import QtQuick
import atlas

ButtonRow {
    id: root

    property var model: []
    property var currentValue: undefined
    property string valueKey: "value"
    property string labelKey: "label"
    property string iconKey: "icon"
    property var isSelected: null // optional (modelData, index) => bool
    property int buttonHeight: 40

    readonly property int currentIndex: {
        const m = root.model ?? [];
        for (let i = 0; i < m.length; ++i) {
            if (root.valueOf(m[i]) === root.currentValue)
                return i;
        }
        return -1;
    }

    signal selected(var value, int index)

    function valueOf(data: var): var {
        return typeof data === "object" && data !== null && root.valueKey in data ? data[root.valueKey] : data;
    }

    function fieldOf(data: var, key: string): string {
        if (typeof data === "object" && data !== null)
            return data[key] ?? "";
        return key === root.labelKey && typeof data === "string" ? data : "";
    }

    function updateChildPositions(): void {
        const items = [];
        for (const child of root.children) {
            if (child && child.visible && ("first" in child) && ("last" in child))
                items.push(child);
        }
        for (let i = 0; i < items.length; i++) {
            items[i].first = i === 0;
            items[i].last = i === items.length - 1;
        }
    }

    spacing: 2

    Component.onCompleted: updateChildPositions()
    onChildrenChanged: Qt.callLater(updateChildPositions)

    Repeater {
        id: repeater

        model: root.model

        delegate: ButtonGroupItem {
            required property int index
            required property var modelData

            implicitHeight: root.buttonHeight
            checked: root.isSelected ? root.isSelected(modelData, index) : root.valueOf(modelData) === root.currentValue
            icon: root.fieldOf(modelData, root.iconKey)
            text: root.fieldOf(modelData, root.labelKey)
            onClicked: root.selected(root.valueOf(modelData), index)
        }
    }
}
