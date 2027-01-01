// The Preferences pages as an M3 Expressive expanded navigation rail
// (m3.material.io/components/navigation-rail/specs): 56dp items whose
// pill indicator hugs the icon and label, secondary-container when active,
// and a target area spanning the full width of the rail.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import atlas
import "../"
import "../containers"

VerticalFadeFlickable {
    id: root

    // [{ label, icon }]
    property var pages: []
    property int currentIndex: 0

    signal selected(int index)

    implicitWidth: 220
    contentHeight: content.implicitHeight
    boundsBehavior: Flickable.StopAtBounds
    clip: true
    fadeAmount: 0.08

    Column {
        id: content

        anchors.left: parent.left
        anchors.right: parent.right

        Repeater {
            model: root.pages

            Item {
                id: item

                required property var modelData
                required property int index

                readonly property bool active: index === root.currentIndex

                width: content.width
                height: 56

                // Active indicator: a full pill around the icon and label.
                StyledRect {
                    id: indicator

                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    implicitWidth: Math.min(parent.width, row.implicitWidth + 32)
                    implicitHeight: 56
                    radius: Tokens.rounding.full
                    color: item.active ? Colours.palette.m3secondaryContainer : Qt.alpha(Colours.palette.m3secondaryContainer, 0)

                    Behavior on color {
                        CAnim {}
                    }

                    StateLayer {
                        id: stateLayer

                        anchors.fill: parent
                        radius: parent.radius
                        color: item.active ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurfaceVariant
                        onClicked: root.selected(item.index)
                    }

                    RowLayout {
                        id: row

                        anchors.left: parent.left
                        anchors.leftMargin: 16
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, indicator.width - 32)
                        spacing: Tokens.spacing.small

                        MaterialIcon {
                            visible: !Colours.tty
                            text: item.modelData.icon
                            color: item.active ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurfaceVariant
                            pointSize: 18
                            fill: item.active ? 1 : 0

                            Behavior on fill {
                                Anim {
                                    type: Anim.DefaultEffects
                                }
                            }
                        }

                        StyledText {
                            Layout.fillWidth: true
                            text: item.modelData.label
                            color: item.active ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurfaceVariant
                            font: Tokens.font.label.large
                            elide: Text.ElideRight
                        }
                    }
                }

                // The target area spans the rail, even where the pill doesn't.
                MouseArea {
                    anchors.left: indicator.right
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.selected(item.index)
                }
            }
        }
    }
}
