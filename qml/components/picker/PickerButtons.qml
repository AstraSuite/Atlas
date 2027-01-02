// Adapted from caelestia-shell (30089ef7, components/filedialog/DialogButtons.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick
import QtQuick.Layouts

Item {
    id: root

    required property PickerState dState

    // The file types offered, as menu items for the filter button.
    property list<MenuItem> filterItems

    Component {
        id: filterItem

        MenuItem {}
    }

    Component.onCompleted: {
        const items = [];
        for (const f of Picker.filters)
            items.push(filterItem.createObject(root, { text: f.label }));
        root.filterItems = items;
    }

    implicitHeight: inner.implicitHeight + inner.anchors.margins * 2

    RowLayout {
        id: inner

        anchors.fill: parent
        anchors.margins: Tokens.padding.medium
        anchors.leftMargin: 0

        spacing: Tokens.spacing.extraSmall

        StyledRect {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.rightMargin: Tokens.spacing.small

            color: Colours.tPalette.m3surfaceContainerHigh
            radius: Tokens.rounding.full

            StyledText {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.margins: Tokens.padding.large

                animate: true
                text: {
                    const d = root.dState;
                    if (d.replacing)
                        return qsTr("\"%1\" is already here, and will be replaced").arg(d.search);
                    if (d.selected.length > 1)
                        return qsTr("%1 files selected").arg(d.selected.filter(e => !e.isDir).length);

                    const entry = d.selectedPath;
                    if (!entry)
                        return d.folderMode ? qsTr("\"%1\" | Folder").arg(d.cwd[d.cwd.length - 1] || "/") : qsTr("No selected file");

                    if (entry.isDir)
                        return qsTr("\"%1\" | Folder").arg(entry.name);

                    return qsTr("\"%1\" | %2 | %3").arg(entry.name).arg(entry.size).arg(entry.mime);
                }
                elide: Text.ElideRight
            }
        }

        SplitButton {
            id: filterButton

            visible: root.filterItems.length > 1
            Layout.rightMargin: Tokens.spacing.small
            type: SplitButton.Tonal
            menuOnTop: true
            menuItems: root.filterItems
            active: root.filterItems[Picker.currentFilter] ?? null
            stateLayer.onClicked: filterButton.expanded = !filterButton.expanded
            menu.onItemSelected: item => Picker.currentFilter = root.filterItems.indexOf(item)
        }

        TextButton {
            id: confirmButton

            Layout.preferredWidth: Math.max(confirmButton.implicitWidth, cancelButton.implicitWidth)
            isRound: true
            horizontalPadding: Tokens.padding.largeIncreased
            verticalPadding: Tokens.padding.medium
            disabled: !root.dState.selectionValid
            text: root.dState.confirmLabel
            onClicked: root.dState.accept()
        }

        TextButton {
            id: cancelButton

            Layout.preferredWidth: Math.max(confirmButton.implicitWidth, cancelButton.implicitWidth)
            type: ButtonBase.Tonal
            isRound: true
            horizontalPadding: Tokens.padding.largeIncreased
            verticalPadding: Tokens.padding.medium
            text: qsTr("Cancel")
            onClicked: Picker.cancel()
        }
    }
}
