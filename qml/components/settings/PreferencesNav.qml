// The Preferences pages as an M3 Expressive navigation rail
// (m3.material.io/components/navigation-rail/specs). Expanded: 56dp items
// whose pill indicator hugs the icon and label. Collapsed: a 96dp rail with
// a 56x32dp indicator around the icon and the label underneath. The menu
// button at the top switches between them; the layout morphs in between.

pragma ComponentBehavior: Bound

import QtQuick
import atlas
import "../"
import "../containers"
import "../controls"

Item {
    id: root

    // [{ label, icon }]
    property var pages: []
    property int currentIndex: 0
    property bool expanded: true

    // 0 collapsed, 1 expanded; everything below interpolates on it.
    property real progress: expanded ? 1 : 0

    readonly property real collapsedWidth: 96
    // Wide enough for the longest page name's pill, and a little room past it.
    readonly property real expandedWidth: Math.max(collapsedWidth, 16 + iconMeasure.width + Tokens.spacing.small + longestLabel + 16 + 8)
    readonly property real longestLabel: {
        // Read the font here, so this is measured again once it's set:
        // the measuring call alone doesn't track it.
        const font = labelMetrics.font;
        let widest = 0;
        for (const page of pages)
            widest = Math.max(widest, labelMetrics.advanceWidth(page.label));
        return Math.ceil(widest);
    }

    MaterialIcon {
        id: iconMeasure

        visible: false
        text: "tune"
        pointSize: 18
    }

    FontMetrics {
        id: labelMetrics

        font: Tokens.font.label.large
    }

    signal selected(int index)

    function mix(a: real, b: real): real {
        return a + (b - a) * progress;
    }

    Behavior on progress {
        Anim {
            type: Anim.DefaultSpatial
        }
    }

    implicitWidth: mix(collapsedWidth, expandedWidth)
    clip: true

    IconButton {
        id: menuButton

        x: root.mix((root.collapsedWidth - width) / 2, 4)
        y: (56 - height) / 2
        type: IconButton.Text
        isRound: true
        icon: root.expanded ? "menu_open" : "menu"
        onClicked: root.expanded = !root.expanded

        StyledToolTip {
            text: root.expanded ? qsTr("Collapse") : qsTr("Expand")
            visible: menuButton.hovered
        }
    }

    VerticalFadeFlickable {
        anchors.fill: parent
        anchors.topMargin: 56 + Tokens.spacing.small
        contentHeight: content.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        fadeAmount: 0.08

        Column {
            id: content

            width: root.width
            spacing: root.mix(Tokens.spacing.small, 0)

            Repeater {
                model: root.pages

                Item {
                    id: item

                    required property var modelData
                    required property int index

                    readonly property bool active: index === root.currentIndex
                    // Labels swap size and place halfway, hidden by the fade.
                    readonly property bool wide: root.progress > 0.5

                    width: content.width
                    height: root.mix(32 + 4 + (item.wide ? 16 : labelText.height) + 4, 56)

                    StyledRect {
                        id: indicator

                        x: root.mix((root.collapsedWidth - 56) / 2, 0)
                        width: root.mix(56, Math.min(item.width, 16 + icon.width + Tokens.spacing.small + labelMeasure.implicitWidth + 16))
                        height: root.mix(32, 56)
                        radius: Tokens.rounding.full
                        color: item.active ? Colours.palette.m3secondaryContainer : Qt.alpha(Colours.palette.m3secondaryContainer, 0)

                        Behavior on color {
                            CAnim {}
                        }

                        StateLayer {
                            anchors.fill: parent
                            radius: parent.radius
                            color: item.active ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurfaceVariant
                            onClicked: root.selected(item.index)
                        }
                    }

                    MaterialIcon {
                        id: icon

                        x: root.mix(indicator.x + (56 - width) / 2, 16)
                        y: indicator.y + (indicator.height - height) / 2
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
                        id: labelText

                        x: item.wide ? icon.x + icon.width + Tokens.spacing.small : (root.collapsedWidth - width) / 2
                        y: item.wide ? indicator.y + (indicator.height - height) / 2 : indicator.y + indicator.height + 4
                        width: item.wide ? Math.min(implicitWidth, item.width - x - 16) : root.collapsedWidth - 8
                        opacity: Math.abs(root.progress * 2 - 1)
                        text: item.modelData.label
                        color: item.active ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurfaceVariant
                        font: item.wide ? Tokens.font.label.large : Tokens.font.label.medium
                        horizontalAlignment: item.wide ? Text.AlignLeft : Text.AlignHCenter
                        wrapMode: item.wide ? Text.NoWrap : Text.WordWrap
                        maximumLineCount: item.wide ? 1 : 2
                        elide: Text.ElideRight
                    }

                    TextMetrics {
                        id: labelMeasure

                        property real implicitWidth: advanceWidth
                        text: item.modelData.label
                        font: Tokens.font.label.large
                    }

                    // The target area spans the rail, even where the pill doesn't.
                    MouseArea {
                        anchors.fill: parent
                        z: -1
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.selected(item.index)
                    }
                }
            }
        }
    }
}
