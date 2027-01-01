import QtQuick
import QtQuick.Layouts
import "../"
import atlas

StyledRect {
    id: root

    signal tabContextMenuRequested(int tabIndex, real globalX, real globalY)
    signal filesDropped(var sourceFiles, string targetDir, real globalX, real globalY)

    readonly property bool hasSplit: TabManager.currentTab ? TabManager.currentTab.isSplit : false
    readonly property bool shouldShow: TabManager.count > 1 || hasSplit
    // Under the address bar: the track is as tall as it, with the gap the
    // address bar keeps in its own row (48 - 30) / 2 below, so the space
    // above and below the track match.
    readonly property int rowGap: 9
    implicitHeight: shouldShow ? (Colours.tty ? 40 : 30 + rowGap) : 0
    visible: implicitHeight > 0
    clip: true
    color: "transparent"

    Behavior on implicitHeight {
        NumberAnimation {
            duration: 180
            easing.type: Easing.OutCubic
        }
    }

    // The track never runs past the window: tabs shrink to share it, and
    // past their smallest it scrolls (wheel or drag), keeping the current
    // tab in view. The + button stays beside it.
    readonly property real addWidth: 36 + 14
    readonly property real trackRoom: Math.max(0, area.width - addWidth)
    readonly property real tabShare: TabManager.count > 0
        ? (trackRoom - track.trackPad * 2 - tabsInner.spacing * (TabManager.count - 1)) / TabManager.count
        : trackRoom

    function showCurrent(): void {
        const item = tabRepeater.itemAt(TabManager.currentIndex);
        if (!item)
            return;
        let x = trackFlick.contentX;
        if (item.x < x)
            x = item.x;
        else if (item.x + item.width > x + trackFlick.width)
            x = item.x + item.width - trackFlick.width;
        scrollAnim.to = Math.max(0, Math.min(x, trackFlick.contentWidth - trackFlick.width));
        scrollAnim.restart();
    }

    Connections {
        target: TabManager
        function onCurrentIndexChanged() { Qt.callLater(root.showCurrent); }
        function onCountChanged() { Qt.callLater(root.showCurrent); }
    }

    Item {
        id: area

        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.topMargin: Colours.tty ? 4 : 0
        anchors.bottomMargin: Colours.tty ? 0 : root.rowGap

        // Concept C: the tabs are one segmented track, drawn like
        // caelestia's breadcrumbs: connected segments with small inner
        // corners, the current one a fully round primaryContainer pill.
        StyledRect {
            id: track

            readonly property real trackPad: Colours.tty ? 0 : Tokens.padding.extraSmall / 2 + 1

            width: Math.min(tabsInner.implicitWidth + trackPad * 2, root.trackRoom)
            height: parent.height
            radius: Tokens.rounding.full
            color: Colours.tty ? "transparent" : Colours.tPalette.m3surfaceContainerHigh

            Flickable {
                id: trackFlick

                anchors.fill: parent
                anchors.margins: track.trackPad
                clip: true
                contentWidth: tabsInner.implicitWidth
                contentHeight: height
                flickableDirection: Flickable.HorizontalFlick
                boundsBehavior: Flickable.StopAtBounds
                onWidthChanged: Qt.callLater(root.showCurrent)

                NumberAnimation {
                    id: scrollAnim

                    target: trackFlick
                    property: "contentX"
                    duration: Tokens.anim.durations.normal
                    easing: Tokens.anim.standard
                }

                WheelHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    onWheel: event => {
                        const d = event.angleDelta.x !== 0 ? event.angleDelta.x : event.angleDelta.y;
                        const max = Math.max(0, trackFlick.contentWidth - trackFlick.width);
                        trackFlick.contentX = Math.max(0, Math.min(max, trackFlick.contentX - d));
                    }
                }

                Row {
                    id: tabsInner

                    height: trackFlick.height
                    spacing: Colours.tty ? -6 : Tokens.spacing.extraSmall / 2 + 1

                    Repeater {
                        id: tabRepeater
                        model: TabManager

                        delegate: Item {
                            id: tabItem

                            required property int index
                            required property string title
                            required property string path
                            required property bool isSplit
                            required property string splitTitle
                            required property string splitPath
                            required property int activePane
                            readonly property bool selected: TabManager.currentIndex === index

                            // As wide as its title wants, but sharing the track when it's
                    // crowded, down to a width that still shows a few letters.
                    readonly property real naturalWidth: isSplit ? Math.min(360, Math.max(240, tabContent.implicitWidth + 50)) : Math.min(220, Math.max(120, tabContent.implicitWidth + 44))
                    readonly property real minWidth: isSplit ? 180 : 110
                    implicitWidth: Math.min(naturalWidth, Math.max(minWidth, root.tabShare * (isSplit ? 1.6 : 1)))
                            anchors.top: parent ? parent.top : undefined
                            anchors.bottom: parent ? parent.bottom : undefined
                            z: tabDragArea.pressed ? 50 : (selected ? 10 : 1)


                            // TTY's active tab: a square cell underlined in the accent
                            Rectangle {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                visible: tabItem.selected && Colours.tty
                                color: Colours.palette.m3surfaceContainerHighest

                                Rectangle {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.bottom: parent.bottom
                                    height: 2
                                    color: Colours.palette.m3primary
                                }
                            }

                            // A segment of the track: round at the track's ends and
                        // when current, small corners where it meets its
                        // neighbours.
                        StyledRect {
                            id: segment

                            readonly property real inner: Tokens.rounding.extraSmall
                            readonly property real full: height / 2
                            readonly property bool first: tabItem.index === 0
                            readonly property bool last: tabItem.index === TabManager.count - 1
                            property real leftRadius: tabItem.selected || first ? full : inner
                            property real rightRadius: tabItem.selected || last ? full : inner

                            anchors.fill: parent
                            visible: !Colours.tty
                            topLeftRadius: leftRadius
                            bottomLeftRadius: leftRadius
                            topRightRadius: rightRadius
                            bottomRightRadius: rightRadius
                            color: {
                                if (tabDropArea.containsDrag)
                                    return Colours.palette.m3tertiaryContainer;
                                if (tabItem.selected)
                                    return Colours.palette.m3primaryContainer;
                                if (tabDragArea.containsMouse)
                                    return Colours.tPalette.m3surfaceContainerHighest;
                                return Qt.alpha(Colours.tPalette.m3surfaceContainerHighest, 0);
                            }

                            Behavior on leftRadius {
                                Anim {
                                    type: Anim.FastSpatial
                                }
                            }
                            Behavior on rightRadius {
                                Anim {
                                    type: Anim.FastSpatial
                                }
                            }
                        }

                            // Drag & Click MouseArea for Tab selection & reordering
                            MouseArea {
                                id: tabDragArea
                                anchors.fill: parent
                                z: 1
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
                                cursorShape: pressed ? Qt.ClosedHandCursor : Qt.PointingHandCursor

                                drag.target: tabItem
                                drag.axis: Drag.XAxis

                                property real startX: 0
                                property bool dragging: false

                                onPressed: mouse => {
                                    if (mouse.button === Qt.LeftButton) {
                                        TabManager.currentIndex = tabItem.index;
                                        if (tabItem.isSplit && TabManager.currentTab) {
                                            let half = tabItem.width / 2;
                                            TabManager.currentTab.activePane = (mouse.x > half) ? 1 : 0;
                                        }
                                        startX = tabItem.x;
                                        dragging = false;
                                    }
                                }

                                onPositionChanged: mouse => {
                                    if (pressed && Math.abs(tabItem.x - startX) > 15) {
                                        dragging = true;
                                    }
                                }

                                onReleased: mouse => {
                                    if (mouse.button === Qt.RightButton) {
                                        let globalPos = mapToItem(null, mouse.x, mouse.y);
                                        root.tabContextMenuRequested(tabItem.index, globalPos.x, globalPos.y);
                                        return;
                                    }
                                    if (mouse.button === Qt.MiddleButton) {
                                        TabManager.closeTab(tabItem.index);
                                        return;
                                    }
                                    if (dragging) {
                                        let totalItemW = tabItem.width + tabsInner.spacing;
                                        let shift = tabItem.x - startX;
                                        let deltaIdx = Math.round(shift / totalItemW);
                                        let newIdx = Math.max(0, Math.min(TabManager.count - 1, tabItem.index + deltaIdx));
                                        if (newIdx !== tabItem.index) {
                                            TabManager.moveTab(tabItem.index, newIdx);
                                        }
                                        tabItem.x = 0;
                                        dragging = false;
                                    }
                                }
                            }

                            // Drag & Drop Target: Drops Files into the Tab's Directory, Opens Tab After Hover Delay
                            DropArea {
                                id: tabDropArea
                                anchors.fill: parent
                                z: 2

                                onEntered: tabOpenTimer.restart()
                                onExited: tabOpenTimer.stop()

                                onDropped: drop => {
                                    tabOpenTimer.stop();
                                    if (!drop.hasUrls) return;
                                    let urls = [];
                                    for (let i = 0; i < drop.urls.length; ++i) {
                                        urls.push(FileUtils.toLocalFile(drop.urls[i]));
                                    }
                                    // Left half of a joined split tab targets primary pane, right half secondary
                                    let destDir = (tabItem.isSplit && drop.x > tabItem.width / 2) ? tabItem.splitPath : tabItem.path;
                                    let filtered = urls.filter(u => u !== destDir);
                                    if (filtered.length === 0 || !destDir) return;

                                    // QML DropEvent does not expose modifiers, query them from the window system
                                    let mods = FileUtils.queryKeyboardModifiers();
                                    if (mods & Qt.ShiftModifier && mods & Qt.ControlModifier) {
                                        for (let i = 0; i < filtered.length; ++i) {
                                            let name = filtered[i].substring(filtered[i].lastIndexOf('/') + 1);
                                            FileOperations.createSymlink(filtered[i], destDir + "/" + name);
                                        }
                                    } else if (mods & Qt.ShiftModifier) {
                                        FileOperations.moveFiles(filtered, destDir);
                                    } else if (mods & Qt.ControlModifier) {
                                        FileOperations.copyFiles(filtered, destDir);
                                    } else {
                                        let globalPos = mapToItem(null, drop.x, drop.y);
                                        root.filesDropped(filtered, destDir, globalPos.x, globalPos.y);
                                    }
                                    drop.accept();
                                }
                            }

                            // Hover-to-Open: Switches to the Tab When a Drag Hovers Over It
                            Timer {
                                id: tabOpenTimer
                                interval: 1000
                                onTriggered: TabManager.currentIndex = tabItem.index
                            }

                            // Single vs Joined Split Tab Content
                            RowLayout {
                                id: tabContent
                                anchors.fill: parent
                                anchors.leftMargin: Colours.tty ? 18 : Tokens.padding.large
                                anchors.rightMargin: Colours.tty ? 14 : Tokens.padding.small
                                spacing: 6
                                z: 10

                                // Primary Pane
                                RowLayout {
                                    id: primaryPaneLayout
                                    Layout.fillWidth: true
                                    spacing: 4

                                    MaterialIcon {
                                        text: "folder"
                                        fill: tabItem.selected && (!tabItem.isSplit || tabItem.activePane === 0) ? 1 : 0
                                        color: tabItem.selected
                                            ? (tabItem.isSplit && tabItem.activePane === 1 ? Colours.palette.m3onSurfaceVariant : (Colours.tty ? Colours.palette.m3primary : Colours.palette.m3onPrimaryContainer))
                                            : Colours.palette.m3onSurfaceVariant
                                        fontStyle: Tokens.font.icon.small
                                    }

                                    StyledText {
                                        Layout.fillWidth: true
                                        text: tabItem.title
                                        color: tabItem.selected
                                            ? (tabItem.isSplit && tabItem.activePane === 1 ? Colours.palette.m3onSurfaceVariant : (Colours.tty ? Colours.palette.m3onSurface : Colours.palette.m3onPrimaryContainer))
                                            : Colours.palette.m3onSurfaceVariant
                                        font: tabItem.selected && (!tabItem.isSplit || tabItem.activePane === 0)
                                            ? Tokens.font.body.builders.small.weight(Font.DemiBold).build()
                                            : Tokens.font.body.small
                                        elide: Text.ElideRight
                                    }

                                    // Close Left / Main Pane Button
                                    Item {
                                        implicitWidth: 20
                                        implicitHeight: 20
                                        visible: tabItem.isSplit || TabManager.count > 1
                                        z: 20

                                        StyledRect {
                                            anchors.fill: parent
                                            radius: Tokens.rounding.full
                                            color: closeHover1.containsMouse ? (tabItem.selected ? Qt.alpha(Colours.palette.m3onPrimaryContainer, 0.12) : Colours.tPalette.m3surfaceContainerHighest) : Qt.alpha(Colours.tPalette.m3surfaceContainerHigh, 0)

                                            MaterialIcon {
                                                anchors.centerIn: parent
                                                text: "close"
                                                fontStyle: Tokens.font.icon.small
                                                color: closeHover1.containsMouse ? Colours.palette.m3error : (tabItem.selected && !Colours.tty ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurfaceVariant)
                                            }
                                        }

                                        MouseArea {
                                            id: closeHover1
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            preventStealing: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: mouse => {
                                                mouse.accepted = true;
                                                if (tabItem.isSplit) {
                                                    TabManager.closeSplitPane(tabItem.index, 0);
                                                } else {
                                                    TabManager.closeTab(tabItem.index);
                                                }
                                            }
                                        }

                                        StyledToolTip {
                                            text: tabItem.isSplit ? qsTr("Close pane") : qsTr("Close tab (Ctrl+W)")
                                            visible: closeHover1.containsMouse
                                        }
                                    }
                                }

                                // Split Tab Joined Divider
                                Rectangle {
                                    visible: tabItem.isSplit
                                    implicitWidth: 1
                                    implicitHeight: 14
                                    color: Colours.palette.m3outlineVariant
                                    opacity: 0.6
                                }

                                // Secondary Split Pane
                                RowLayout {
                                    id: secondaryPaneLayout
                                    visible: tabItem.isSplit
                                    Layout.fillWidth: true
                                    spacing: 4

                                    MaterialIcon {
                                        text: "folder"
                                        fill: tabItem.selected && tabItem.activePane === 1 ? 1 : 0
                                        color: tabItem.selected
                                            ? (tabItem.activePane === 1 ? (Colours.tty ? Colours.palette.m3tertiary : Colours.palette.m3onPrimaryContainer) : Colours.palette.m3onSurfaceVariant)
                                            : Colours.palette.m3onSurfaceVariant
                                        fontStyle: Tokens.font.icon.small
                                    }

                                    StyledText {
                                        Layout.fillWidth: true
                                        text: tabItem.splitTitle
                                        color: tabItem.selected
                                            ? (tabItem.activePane === 1 ? (Colours.tty ? Colours.palette.m3onSurface : Colours.palette.m3onPrimaryContainer) : Colours.palette.m3onSurfaceVariant)
                                            : Colours.palette.m3onSurfaceVariant
                                        font: tabItem.selected && tabItem.activePane === 1
                                            ? Tokens.font.body.builders.small.weight(Font.DemiBold).build()
                                            : Tokens.font.body.small
                                        elide: Text.ElideRight
                                    }

                                    // Close Secondary Pane Button
                                    Item {
                                        implicitWidth: 20
                                        implicitHeight: 20
                                        z: 20

                                        StyledRect {
                                            anchors.fill: parent
                                            radius: Tokens.rounding.full
                                            color: closeHover2.containsMouse ? (tabItem.selected ? Qt.alpha(Colours.palette.m3onPrimaryContainer, 0.12) : Colours.tPalette.m3surfaceContainerHighest) : Qt.alpha(Colours.tPalette.m3surfaceContainerHigh, 0)

                                            MaterialIcon {
                                                anchors.centerIn: parent
                                                text: "close"
                                                fontStyle: Tokens.font.icon.small
                                                color: closeHover2.containsMouse ? Colours.palette.m3error : (tabItem.selected && !Colours.tty ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurfaceVariant)
                                            }
                                        }

                                        MouseArea {
                                            id: closeHover2
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            preventStealing: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: mouse => {
                                                mouse.accepted = true;
                                                TabManager.closeSplitPane(tabItem.index, 1);
                                            }
                                        }

                                        StyledToolTip {
                                            text: qsTr("Close pane")
                                            visible: closeHover2.containsMouse
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Row {
            anchors.left: track.right
            height: parent.height

            Item {
                width: 14
                height: area.height

                Rectangle {
                    anchors.centerIn: parent
                    width: 1
                    height: 16
                    color: Colours.palette.m3outlineVariant
                    opacity: 0.6
                }
            }

            Item {
                width: 36
                height: area.height
                z: 2

                StyledRect {
                    anchors.centerIn: parent
                    implicitWidth: 28
                    implicitHeight: 28
                    radius: Tokens.rounding.full
                    color: addHover.containsMouse ? Colours.tPalette.m3surfaceContainerHigh : Qt.alpha(Colours.tPalette.m3surfaceContainerHigh, 0)


                    MaterialIcon {
                        anchors.centerIn: parent
                        text: "add"
                        color: Colours.palette.m3onSurface
                        fontStyle: Tokens.font.icon.small
                    }

                    MouseArea {
                        id: addHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: TabManager.newTab()
                    }

                    StyledToolTip {
                        text: qsTr("New tab (Ctrl+T)")
                        visible: addHover.containsMouse
                    }
                }
            }
        }
    }
}
