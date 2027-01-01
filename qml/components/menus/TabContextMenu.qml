import QtQuick
import QtQuick.Layouts
import "../"
import atlas

MouseArea {
    id: root

    property bool expanded: false
    property real menuX: 0
    property real menuY: 0
    property int targetTabIndex: -1
    readonly property var targetTab: targetTabIndex >= 0 ? TabManager.tabAt(targetTabIndex) : null
    readonly property bool targetSplit: targetTab ? targetTab.isSplit : false

    function open(x, y, idx) {
        menuX = x;
        menuY = y;
        targetTabIndex = idx;
        expanded = true;
    }

    anchors.fill: parent
    z: 999
    visible: opacity > 0.01
    enabled: expanded
    hoverEnabled: expanded
    acceptedButtons: Qt.LeftButton | Qt.RightButton
    onClicked: expanded = false

    opacity: expanded ? 1.0 : 0.0
    Behavior on opacity { Anim { type: Anim.FastEffects } }

    LazyContent {
        expanded: root.expanded
        sourceComponent: Item {
            StyledRect {
                id: menuCard

                x: Math.min(Math.max(8, root.menuX), root.width - width - 8)
                y: Math.min(Math.max(8, root.menuY), root.height - height - 8)

                implicitWidth: menuCol.implicitWidth + (Colours.tty ? 0 : Tokens.padding.extraSmall * 2)
                implicitHeight: menuCol.implicitHeight + (Colours.tty ? 26 : Tokens.padding.extraSmall * 2)

                radius: Tokens.rounding.large
                color: Colours.palette.m3surfaceContainerLow

                scale: root.expanded ? 1.0 : 0.94
                Behavior on scale { Anim { type: Anim.FastEffects; easing: Tokens.anim.standard } }

                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: mouse => mouse.accepted = true
                }

                TtyBox {
                    anchors.fill: parent
                    title: qsTr("tab")
                }

                ColumnLayout {
                    id: menuCol
                    anchors.fill: parent
                    anchors.margins: Colours.tty ? 0 : Tokens.padding.extraSmall
                    anchors.topMargin: Colours.tty ? 18 : Tokens.padding.extraSmall
                    anchors.bottomMargin: Colours.tty ? 8 : Tokens.padding.extraSmall
                    spacing: 0

                    // Split Tab Side-by-Side
                    StyledRect {
                        Layout.fillWidth: true
                        implicitWidth: mi1Row.implicitWidth + 24
                        implicitHeight: Colours.tty ? 26 : 36
                        radius: Tokens.rounding.medium
                        color: "transparent"

                        TtyMenuRow {
                            anchors.fill: parent
                            visible: Colours.tty
                            text: root.targetSplit ? qsTr("Unsplit Tab") : qsTr("Split Tab Side-by-Side")
                            hovered: mi1Hover.containsMouse
                            shortcut: "view.split"
                        }

                        RowLayout {
                            id: mi1Row
                            visible: !Colours.tty
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 8
                            MaterialIcon { Layout.preferredWidth: 20; text: root.targetSplit ? "crop_square" : "splitscreen_right"; fontStyle: Tokens.font.icon.small; color: Colours.palette.m3onSurfaceVariant }
                            StyledText { text: root.targetSplit ? qsTr("Unsplit Tab") : qsTr("Split Tab Side-by-Side"); font: Tokens.font.body.medium; color: Colours.palette.m3onSurface }
                        }

                        StateLayer {
                            id: mi1Hover
                            hoverEnabled: true
                            stateOpacity: !Colours.tty && (containsMouse || manualHoverOverride) ? 0.08 : 0
                            onClicked: {
                                root.expanded = false;
                                // Unsplitting keeps the pane in use and closes the other.
                                if (root.targetSplit)
                                    TabManager.closeSplitPane(root.targetTabIndex, root.targetTab.activePane === 0 ? 1 : 0);
                                else
                                    TabManager.splitTabWith(root.targetTabIndex, "");
                            }
                        }
                    }

                    // Duplicate Tab
                    StyledRect {
                        Layout.fillWidth: true
                        implicitWidth: mi2Row.implicitWidth + 24
                        implicitHeight: Colours.tty ? 26 : 36
                        radius: Tokens.rounding.medium
                        color: "transparent"

                        TtyMenuRow {
                            anchors.fill: parent
                            visible: Colours.tty
                            text: qsTr("Duplicate Tab")
                            hovered: mi2Hover.containsMouse
                        }

                        RowLayout {
                            id: mi2Row
                            visible: !Colours.tty
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 8
                            MaterialIcon { Layout.preferredWidth: 20; text: "content_copy"; fontStyle: Tokens.font.icon.small; color: Colours.palette.m3onSurfaceVariant }
                            StyledText { text: qsTr("Duplicate Tab"); font: Tokens.font.body.medium; color: Colours.palette.m3onSurface }
                        }

                        StateLayer {
                            id: mi2Hover
                            hoverEnabled: true
                            stateOpacity: !Colours.tty && (containsMouse || manualHoverOverride) ? 0.08 : 0
                            onClicked: {
                                root.expanded = false;
                                TabManager.duplicateTab(root.targetTabIndex);
                            }
                        }
                    }

                    // Open in New Window
                    StyledRect {
                        Layout.fillWidth: true
                        implicitWidth: mi4Row.implicitWidth + 24
                        implicitHeight: Colours.tty ? 26 : 36
                        radius: Tokens.rounding.medium
                        color: "transparent"
                        visible: TabManager.count > 1

                        TtyMenuRow {
                            anchors.fill: parent
                            visible: Colours.tty
                            text: qsTr("Open in New Window")
                            hovered: mi4Hover.containsMouse
                        }

                        RowLayout {
                            id: mi4Row
                            visible: !Colours.tty
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 8
                            MaterialIcon { Layout.preferredWidth: 20; text: "open_in_new"; fontStyle: Tokens.font.icon.small; color: Colours.palette.m3onSurfaceVariant }
                            StyledText { text: qsTr("Open in New Window"); font: Tokens.font.body.medium; color: Colours.palette.m3onSurface }
                        }

                        StateLayer {
                            id: mi4Hover
                            hoverEnabled: true
                            stateOpacity: !Colours.tty && (containsMouse || manualHoverOverride) ? 0.08 : 0
                            onClicked: {
                                root.expanded = false;
                                TabManager.detachTab(root.targetTabIndex);
                            }
                        }
                    }

                    // Close Tab
                    StyledRect {
                        Layout.fillWidth: true
                        implicitWidth: mi3Row.implicitWidth + 24
                        implicitHeight: Colours.tty ? 26 : 36
                        radius: Tokens.rounding.medium
                        color: "transparent"
                        visible: TabManager.count > 1

                        TtyMenuRow {
                            anchors.fill: parent
                            visible: Colours.tty
                            text: qsTr("Close Tab")
                            hovered: mi3Hover.containsMouse
                            danger: true
                            shortcut: "tabs.close"
                        }

                        RowLayout {
                            id: mi3Row
                            visible: !Colours.tty
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 12
                            spacing: 8
                            MaterialIcon { Layout.preferredWidth: 20; text: "close"; fontStyle: Tokens.font.icon.small; color: Colours.palette.m3error }
                            StyledText { text: qsTr("Close Tab"); font: Tokens.font.body.medium; color: Colours.palette.m3error }
                        }

                        StateLayer {
                            id: mi3Hover
                            hoverEnabled: true
                            stateOpacity: !Colours.tty && (containsMouse || manualHoverOverride) ? 0.08 : 0
                            onClicked: {
                                root.expanded = false;
                                TabManager.closeTab(root.targetTabIndex);
                            }
                        }
                    }
                }
            }
        }
    }
}
