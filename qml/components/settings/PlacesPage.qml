// The Places & Devices page of Preferences, laid out like the lists in
// caelestia-shell's Nexus: drag places to reorder them, switch places and
// devices on and off in the sidebar, and edit or remove bookmarks.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../"
import "../containers"
import "../controls"
import atlas

Item {
    id: root

    property var places: PlacesModel.allPlaces()
    property var allDevicesList: []

    signal editPlaceRequested(int index, string name, string path, string iconName, bool isCustom)

    function refreshDevices() {
        allDevicesList = DriveManager.allDevices();
    }

    function refreshPlaces() {
        // Rebuilding the list mid-drag would drop the row being held.
        if (placesEditor.busy)
            placesRefresh.restart();
        else
            places = PlacesModel.allPlaces();
    }

    // After a drop the rows already show the new order; wait for the row to
    // settle before swapping in the model's copy.
    Timer {
        id: placesRefresh

        interval: Tokens.anim.durations.normal
        onTriggered: root.refreshPlaces()
    }

    Timer {
        id: devicesRefresh

        interval: Tokens.anim.durations.small
        onTriggered: root.refreshDevices()
    }

    Connections {
        target: PlacesModel

        function onCountChanged() {
            placesRefresh.restart();
        }
        function onDataChanged() {
            placesRefresh.restart();
        }
        function onModelReset() {
            placesRefresh.restart();
        }
    }

    VerticalFadeFlickable {
        id: flickable

        anchors.fill: parent
        contentWidth: width
        contentHeight: column.implicitHeight + Tokens.padding.medium
        clip: true
        fadeAmount: 0.08
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: StyledScrollBar {
            flickable: flickable
        }

        ColumnLayout {
            id: column

            width: flickable.width
            spacing: Tokens.spacing.small

            StyledText {
                text: qsTr("Places")
                color: Colours.palette.m3primary
                font: Tokens.font.label.large
            }

            StyledText {
                Layout.fillWidth: true
                text: qsTr("Drag a place to move it. The switch shows it in the sidebar.")
                color: Colours.palette.m3outline
                font: Tokens.font.label.small
                wrapMode: Text.WordWrap
            }

            ListEditor {
                id: placesEditor

                first: true
                last: true
                values: root.places

                function labelFor(item: var): string {
                    return item.name;
                }
                function subtextFor(item: var): string {
                    return item.path;
                }
                function iconFor(item: var): string {
                    return item.iconName;
                }
                function toggledFor(item: var): bool {
                    return !item.hidden;
                }
                function movableFor(item: var): bool {
                    return item.movable;
                }
                function editableFor(item: var): bool {
                    return item.movable;
                }
                function removableFor(item: var): bool {
                    return item.isCustom;
                }

                onItemMoved: (from, to) => PlacesModel.moveAnyPlace(from, to)
                onItemToggled: (index, checked) => {
                    const place = valueAt(index);
                    if (!place)
                        return;
                    if (checked)
                        PlacesModel.unhidePlace(place.path);
                    else
                        PlacesModel.hidePlace(place.path);
                }
                onItemRemoved: index => {
                    const place = valueAt(index);
                    if (place)
                        PlacesModel.removePlaceByPath(place.path);
                }
                onItemEdited: index => {
                    const place = valueAt(index);
                    if (place)
                        root.editPlaceRequested(-1, place.name, place.path, place.iconName, place.isCustom);
                }
            }

            StyledText {
                Layout.topMargin: Tokens.spacing.medium
                text: qsTr("Devices")
                color: Colours.palette.m3primary
                font: Tokens.font.label.large
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Repeater {
                    model: root.allDevicesList

                    ToggleRow {
                        required property int index
                        required property var modelData

                        first: index === 0
                        last: index === root.allDevicesList.length - 1
                        iconName: modelData.kind === "phone" ? "smartphone" : modelData.kind === "network" ? "lan" : modelData.isRemovable ? "usb" : "hard_drive"
                        text: modelData.name + (modelData.sizeFormatted ? ` (${modelData.sizeFormatted})` : "")
                        subtext: [modelData.devicePath, modelData.fsType, modelData.mountPoint || qsTr("not mounted")].filter(s => s).join(" • ")
                        checked: !modelData.isHidden
                        onToggled: {
                            DriveManager.toggleDeviceHidden(modelData.devicePath);
                            devicesRefresh.restart();
                        }
                    }
                }
            }

            StyledText {
                visible: root.allDevicesList.length === 0
                text: qsTr("No devices found")
                color: Colours.palette.m3outline
                font: Tokens.font.body.small
            }
        }
    }
}
