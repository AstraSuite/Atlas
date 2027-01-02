pragma ComponentBehavior: Bound

// Adapted from caelestia-shell (30089ef7, components/filedialog/HeaderBar.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick
import QtQuick.Layouts

Item {
    id: root

    required property PickerState dState

    implicitHeight: Math.max(backButton.implicitHeight, upButton.implicitHeight, location.implicitHeight) + Tokens.padding.medium * 2

    NavButton {
        id: backButton

        disabled: root.dState.cwdStack.length === 0
        icon: "arrow_back"
        onClicked: root.dState.cdBack()
    }

    NavButton {
        id: upButton

        anchors.left: backButton.right
        anchors.leftMargin: Tokens.spacing.extraSmall / 2

        disabled: root.dState.cwd.length <= 1
        icon: "arrow_upward"
        label.anchors.verticalCenterOffset: 0
        onClicked: root.dState.cdUp()
    }

    StyledRect {
        id: location

        anchors.left: upButton.right
        anchors.right: searchToggle.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: Tokens.spacing.small
        anchors.rightMargin: Tokens.spacing.small
        anchors.margins: Tokens.padding.medium

        radius: Tokens.rounding.full
        color: Colours.tPalette.m3surfaceContainerHigh

        implicitHeight: pathComponents.implicitHeight + pathComponents.anchors.margins * 2

        ButtonRow {
            id: pathComponents

            anchors.fill: parent
            anchors.margins: Tokens.padding.extraSmall

            spacing: Tokens.spacing.extraSmall

            AnimatedRepeater {
                id: repeater

                // -1 so we don't show root unless it's the only one
                model: Math.max(root.dState.cwd.length - 1, 1)

                removeDuration: Tokens.anim.durations.expressiveSlowEffects

                TextButton {
                    id: folder

                    required property int index
                    readonly property bool ignoreLayout: AnimatedRepeater.removing // For ButtonRow

                    Component.onCompleted: {
                        text = root.dState.cwd[index + 1] || "/";
                        label.animate = true;
                    }

                    isRound: true
                    shapeMorph: true
                    font: Tokens.font.label.medium
                    horizontalPadding: Tokens.padding.large
                    disabled: index === repeater.count - 1
                    onClicked: root.dState.cdTo(root.dState.cwd.slice(0, index + 2))

                    topLeftRadius: index === 0 ? Tokens.rounding.full : undefined
                    bottomLeftRadius: index === 0 ? Tokens.rounding.full : undefined

                    inactiveColour: Qt.alpha(Colours.palette.m3primaryContainer, 0)
                    inactiveOnColour: Colours.palette.m3onSurfaceVariant
                    disabledColour: Colours.palette.m3primaryContainer
                    disabledOnColour: Colours.palette.m3onPrimaryContainer

                    opacity: AnimatedRepeater.adding || AnimatedRepeater.removing ? 0 : 1

                    Behavior on opacity {
                        Anim {
                            type: Anim.SlowEffects
                        }
                    }

                    Behavior on implicitWidth {
                        enabled: !folder.AnimatedRepeater.adding

                        Anim {}
                    }

                    Connections {
                        function onCwdChanged(): void {
                            const label = root.dState.cwd[folder.index + 1];
                            if (repeater.count === 1 || label !== undefined)
                                folder.text = label || "/";
                        }

                        target: root.dState
                    }
                }
            }

            Item {
                property bool fillWidth: true // For ButtonRow
            }
        }
    }

    // Search subfolders: the search field then looks in every folder below.
    NavButton {
        id: searchToggle

        anchors.right: viewModeButton.left
        anchors.rightMargin: Tokens.spacing.small
        implicitWidth: height

        type: ButtonBase.Tonal
        icon: "manage_search"
        isToggle: true
        checked: root.dState.searchSubfolders
        disabled: root.dState.save
        onClicked: root.dState.searchSubfolders = !root.dState.searchSubfolders

        StyledToolTip {
            text: root.dState.searchSubfolders ? qsTr("Searching subfolders") : qsTr("Search subfolders (%1)").arg((ShortcutManager.bindings["nav.searchSubfolders"] || [])[0] || "")
            visible: searchToggle.hovered
        }
    }

    // View mode as in the file manager: the left half steps to the next
    // mode, the arrow lists them all.
    SplitButton {
        id: viewModeButton

        anchors.right: hiddenToggle.left
        anchors.rightMargin: Tokens.spacing.small
        anchors.verticalCenter: parent.verticalCenter

        type: SplitButton.Tonal
        horizontalPadding: Tokens.padding.small
        verticalPadding: Tokens.padding.extraSmall

        active: menuItems[Math.max(0, Math.min(menuItems.length - 1, root.dState.viewMode))]
        stateLayer.onClicked: root.dState.viewMode = (root.dState.viewMode + 1) % menuItems.length
        menu.onItemSelected: item => root.dState.viewMode = item.value

        menuItems: [
            MenuItem {
                icon: "grid_view"
                text: qsTr("Icons")
                activeText: ""
                value: 0
            },
            MenuItem {
                icon: "view_list"
                text: qsTr("Details")
                activeText: ""
                value: 1
            },
            MenuItem {
                icon: "view_compact"
                text: qsTr("Compact")
                activeText: ""
                value: 2
            }
        ]

        StyledToolTip {
            text: qsTr("View mode (Ctrl+1, Ctrl+2, Ctrl+3)")
            visible: viewModeButton.stateLayer.containsMouse && !viewModeButton.expanded
        }
    }

    NavButton {
        id: hiddenToggle

        anchors.right: parent.right
        implicitWidth: height

        type: ButtonBase.Tonal
        icon: "visibility"
        isToggle: true
        checked: root.dState.showHidden
        onClicked: root.dState.showHidden = !root.dState.showHidden
    }

    component NavButton: IconButton {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.margins: Tokens.padding.medium
        implicitWidth: {
            const w = height - Tokens.padding.extraSmall * 2;
            return w + (w % 2);
        }

        type: ButtonBase.Text
        isRound: true
    }
}
