pragma ComponentBehavior: Bound

// Adapted from caelestia-shell (30089ef7, components/filedialog/FolderContents.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick
import QtQuick.Layouts
import AtlasShapes

Item {
    id: root

    required property PickerState dState

    // Icons: a tile per file, sized by the zoom. Details: a row per file with
    // its size, date and type. Compact: smaller rows, several to a line.
    readonly property int viewMode: dState.viewMode
    readonly property bool rows: viewMode !== 0
    readonly property int itemWidth: Math.round(dState.zoom + 60)
    readonly property int rowIconSize: Math.max(16, Math.min(64, Math.round(22 * dState.zoom / 80)))
    readonly property int compactWidth: Math.round(Math.max(200, 160 + dState.zoom))

    function navBy(delta: int): void {
        if (grid.count === 0)
            return;

        const current = root.dState.selectedPath;
        let cur = -1;
        for (let i = 0; current && i < filtered.rowCount(); i++) {
            if (filtered.entryAt(i)?.path === current.path) {
                cur = i;
                break;
            }
        }
        const next = Math.max(0, Math.min(grid.count - 1, cur + delta));
        root.dState.select(filtered.entryAt(next), false);
    }

    function navLeft(): void {
        navBy(-1);
    }

    function navRight(): void {
        navBy(1);
    }

    function navUp(): void {
        navBy(-grid.resolvedColumns);
    }

    function navDown(): void {
        navBy(grid.resolvedColumns);
    }

    function open(entry): void {
        // A subfolder search lists folders from anywhere below, so go by path.
        if (entry.isDir && root.dState.deepSearching)
            root.dState.cdToPath(entry.path);
        else if (entry.isDir)
            root.dState.cdInto(entry.name);
        else if (root.dState.save)
            root.dState.pickName(entry.name);
        else if (!root.dState.folderMode)
            Picker.accept([entry.path]);
    }

    Connections {
        function onCwdPathChanged(): void {
            root.dState.select(null, false);
        }

        target: root.dState
    }

    Behavior on opacity {
        Anim {
            type: Anim.DefaultEffects
        }
    }

    Loader {
        asynchronous: true
        anchors.fill: parent

        opacity: grid.count === 0 ? 1 : 0
        active: opacity > 0
        z: active ? 1 : 0

        sourceComponent: MouseArea {
            id: noFiles

            property int clicks
            property int exitTrigger

            onPressed: clicks++
            opacity: clicks > 10 && clicks < 15 ? 0 : 1

            Behavior on opacity {
                Anim {
                    type: Anim.SlowEffects
                }
            }

            Timer {
                running: noFiles.clicks >= 16
                interval: Tokens.anim.durations.expressiveFastEffects + Tokens.anim.durations.expressiveDefaultEffects
                onTriggered: {
                    if (noFiles.exitTrigger === 0) {
                        interval = 300;
                        running = true;
                    } else if (noFiles.exitTrigger === 1) {
                        noFiles.opacity = 0;
                        interval = Tokens.anim.durations.expressiveSlowEffects;
                        running = true;
                    } else {
                        Picker.cancel();
                    }
                    noFiles.exitTrigger++;
                }
            }

            ColumnLayout {
                anchors.centerIn: parent
                spacing: Tokens.spacing.extraSmall

                MaterialShape {
                    Layout.alignment: Qt.AlignHCenter
                    color: Colours.tPalette.m3surfaceContainerHigh
                    shape: MaterialShape.Ghostish
                    implicitSize: noFilesIcon.implicitHeight + Tokens.padding.large * 2

                    MaterialIcon {
                        id: noFilesIcon

                        anchors.centerIn: parent
                        text: "folder_open"
                        color: Colours.palette.m3onSurfaceVariant
                        fontStyle: Tokens.font.icon.extraLarge
                    }

                    Behavior on color {
                        CAnim {}
                    }
                }

                StyledText {
                    Layout.topMargin: Tokens.spacing.small
                    Layout.alignment: Qt.AlignHCenter
                    text: {
                        if (root.dState.deepSearching)
                            return model.isLoading ? qsTr("Searching…") : qsTr("Nothing found");
                        if (noFiles.clicks >= 12)
                            return qsTr("This folder is done with you");
                        if (noFiles.clicks >= 6)
                            return qsTr("This folder is annoyed");
                        return qsTr("This folder is empty");
                    }
                    color: Colours.palette.m3onSurfaceVariant
                    font: Tokens.font.title.medium
                    animate: true
                }

                StyledText {
                    Layout.alignment: Qt.AlignHCenter
                    text: {
                        if (root.dState.deepSearching)
                            return qsTr("Looking in %1 and every folder inside it").arg(root.dState.cwd[root.dState.cwd.length - 1] || "/");
                        if (noFiles.clicks >= 16)
                            return qsTr("You win. I'm out.");
                        if (noFiles.clicks >= 12)
                            return qsTr("Why are you still here?? Go touch some grass.");
                        if (noFiles.clicks >= 8)
                            return qsTr("I really will leave...");
                        if (noFiles.clicks >= 6)
                            return qsTr("That's it, I'm leaving.");
                        if (noFiles.clicks >= 3)
                            return qsTr("Stop clicking me. Can't a folder be empty in peace?");
                        if (noFiles.clicks >= 1)
                            return qsTr("Hey. There really is nothing here...");
                        return qsTr("Nothing to see here... I mean it, really.");
                    }
                    color: Colours.palette.m3outline
                    font: Tokens.font.body.medium
                    animate: true
                }
            }
        }

        Behavior on opacity {
            Anim {
                type: Anim.DefaultEffects
            }
        }
    }

    VerticalFadeFlickable {
        id: view

        anchors.fill: parent
        anchors.margins: Tokens.padding.medium
        anchors.rightMargin: Tokens.padding.small + Tokens.padding.medium

        contentWidth: width
        contentHeight: grid.implicitHeight

        clip: true

        StyledScrollBar.vertical: StyledScrollBar {
            flickable: view
        }

        // Ctrl+wheel zooms, as in the file manager.
        WheelHandler {
            acceptedModifiers: Qt.ControlModifier
            onWheel: event => {
                if (event.angleDelta.y > 0)
                    root.dState.zoomIn();
                else if (event.angleDelta.y < 0)
                    root.dState.zoomOut();
                event.accepted = true;
            }
        }

        LazyGridView {
            id: grid

            anchors.left: parent.left
            anchors.right: parent.right
            implicitHeight: contentHeight

            columns: root.viewMode === 1 ? 1 : 0
            cellWidth: root.viewMode === 2 ? root.compactWidth : root.itemWidth
            columnSpacing: Tokens.spacing.extraSmall
            rowSpacing: Tokens.spacing.extraSmall
            removeDuration: Tokens.anim.durations.expressiveDefaultEffects

            useCustomViewport: true
            viewport: Qt.rect(0, view.contentY, width, view.height)

            model: FilterModel {
                id: filtered

                // A subfolder search is done by the model; the filter only
                // narrows the open folder.
                filter: root.dState.save || root.dState.searchSubfolders ? "" : root.dState.search
                propertyName: "name"
                sourceModel: FileSystemModel {
                    id: model

                    path: root.dState.cwdPath
                    showHidden: root.dState.showHidden
                    showDirsFirst: true
                    nameFilters: Picker.patterns
                    searchSubfolders: root.dState.searchSubfolders
                    searchQuery: root.dState.deepSearching ? root.dState.search : ""
                }
            }

            delegate: FileEntry {}

            FrameAnimation {
                running: grid.animating
                onTriggered: grid.step(frameTime)
            }
        }
    }

    component FileEntry: Item {
        id: item

        required property var modelData

        readonly property bool isCurrentItem: modelData && root.dState.isSelected(modelData.path)
        readonly property int radius: root.rows ? Tokens.rounding.medium : Tokens.rounding.largeIncreased
        readonly property string thumbSource: {
            const file = item.modelData;
            if (!file || !file.hasThumbnail)
                return "";
            const t = file.lastModified ? file.lastModified.getTime() : file.size;
            return "image://thumb/" + file.path + "?t=" + t;
        }
        // Where a subfolder search found it, from the open folder down.
        readonly property string location: {
            if (!root.dState.deepSearching || !modelData)
                return "";
            const base = root.dState.cwdPath === "/" ? "" : root.dState.cwdPath;
            const parent = modelData.path.substring(0, modelData.path.lastIndexOf("/"));
            return parent.startsWith(base) ? (parent.substring(base.length + 1) || ".") : parent;
        }

        implicitWidth: root.rows ? grid.resolvedCellWidth : root.itemWidth
        implicitHeight: root.rows ? row.implicitHeight + Tokens.padding.small * 2 : icon.implicitHeight + name.anchors.topMargin + name.implicitHeight + Tokens.padding.medium * 2

        opacity: LazyGridView.adding || LazyGridView.removing ? 0 : 1

        StyledRect {
            anchors.fill: parent
            anchors.margins: item.isCurrentItem || root.rows ? 0 : Tokens.padding.medium
            radius: item.radius
            color: Qt.alpha(Colours.palette.m3primaryContainer, item.isCurrentItem ? 1 : 0)

            Behavior on anchors.margins {
                Anim {
                    type: Anim.DefaultEffects
                }
            }
        }

        StateLayer {
            onClicked: mouse => root.dState.select(item.modelData, (mouse.modifiers & Qt.ControlModifier) !== 0)
            onDoubleClicked: root.open(item.modelData)
        }

        // Icons
        Visual {
            id: icon

            visible: !root.rows
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: Tokens.padding.medium

            implicitWidth: root.itemWidth - Tokens.padding.extraLarge * 2
            implicitHeight: implicitWidth
            width: implicitWidth
            height: implicitHeight
            opacity: !ready ? 0 : item.modelData?.name.startsWith(".") ? 0.5 : 1

            source: visible ? item.thumbSource : ""
            fallbackSource: visible && item.modelData ? item.modelData.iconSource : ""

            Behavior on opacity {
                Anim {
                    type: Anim.DefaultEffects
                }
            }
        }

        StyledText {
            id: name

            visible: !root.rows
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: icon.bottom
            anchors.topMargin: Tokens.spacing.extraSmall
            anchors.margins: Tokens.padding.small

            color: item.isCurrentItem ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
            font: Tokens.font.body.small
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere

            text: item.modelData ? item.modelData.name : ""
        }

        // Details and compact
        RowLayout {
            id: row

            visible: root.rows
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: Tokens.padding.medium
            anchors.rightMargin: Tokens.padding.medium
            spacing: Tokens.spacing.medium

            Visual {
                Layout.preferredWidth: root.rowIconSize
                Layout.preferredHeight: root.rowIconSize
                implicitWidth: root.rowIconSize
                implicitHeight: root.rowIconSize
                opacity: !ready ? 0 : item.modelData?.name.startsWith(".") ? 0.5 : 1

                source: row.visible ? item.thumbSource : ""
                fallbackSource: row.visible && item.modelData ? item.modelData.iconSource : ""
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                StyledText {
                    Layout.fillWidth: true
                    color: item.isCurrentItem ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
                    font: root.viewMode === 1 ? Tokens.font.body.medium : Tokens.font.body.small
                    elide: Text.ElideMiddle
                    text: item.modelData ? item.modelData.name : ""
                }

                // In compact rows the search location goes under the name.
                StyledText {
                    Layout.fillWidth: true
                    visible: root.viewMode === 2 && item.location.length > 0
                    color: item.isCurrentItem ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurfaceVariant
                    font: Tokens.font.label.small
                    elide: Text.ElideMiddle
                    text: item.location
                }
            }

            DetailCell {
                selected: item.isCurrentItem
                visible: root.viewMode === 1 && item.location.length > 0
                Layout.preferredWidth: Math.round(grid.width * 0.22)
                elide: Text.ElideMiddle
                text: item.location
            }

            DetailCell {
                selected: item.isCurrentItem
                Layout.preferredWidth: 90
                horizontalAlignment: Text.AlignRight
                text: item.modelData && !item.modelData.isDir ? item.modelData.formattedSize : ""
            }

            DetailCell {
                selected: item.isCurrentItem
                Layout.preferredWidth: 150
                text: item.modelData ? item.modelData.formattedDate : ""
            }

            DetailCell {
                selected: item.isCurrentItem
                visible: root.viewMode === 1 && item.location.length === 0
                Layout.preferredWidth: Math.round(grid.width * 0.18)
                text: item.modelData ? item.modelData.mimeDescription : ""
            }
        }

        Behavior on implicitHeight {
            enabled: item.LazyGridView.ready

            Anim {}
        }

        Behavior on opacity {
            Anim {
                type: Anim.DefaultEffects
            }
        }
    }

    // A details column: dimmer than the name, shown only in the details view.
    component DetailCell: StyledText {
        property bool selected

        visible: root.viewMode === 1
        color: selected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurfaceVariant
        font: Tokens.font.body.small
        elide: Text.ElideRight
    }
}
