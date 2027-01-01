import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../"
import "../containers"
import atlas
import "../../utils/FileNameHelper.js" as FileNameHelper

Item {
    id: root

    required property var model
    required property var activeTab
    property real zoomSize: 80
    readonly property int iconSize: Math.max(16, Math.min(64, Math.round(22 * zoomSize / 80)))
    readonly property int rowHeight: Math.max(36, iconSize + 14)
    property int paneIndex: 0
    property int currentIndex: listView.currentIndex
    readonly property var currentItem: {
        if (listView.currentIndex >= 0 && root.model && listView.currentIndex < root.model.count) {
            return root.model.get(listView.currentIndex);
        }
        if (selectedPaths.length > 0 && root.model) {
            let idx = root.model.indexOfPath(selectedPaths[0]);
            if (idx >= 0) return root.model.get(idx);
        }
        if (listView.currentItem && listView.currentItem.modelData) {
            return listView.currentItem.modelData;
        }
        return null;
    }
    property var selectedPaths: []
    property int anchorIndex: -1
    readonly property bool isRecent: root.activeTab
        && (root.activeTab.isSplit && root.paneIndex === 1 ? root.activeTab.splitPath : root.activeTab.currentPath).startsWith("recent:")

    readonly property bool isTrash: root.activeTab && (
        ((root.activeTab.isSplit && root.paneIndex === 1 ? root.activeTab.splitPath : root.activeTab.currentPath).indexOf("Trash") !== -1)
        || ((root.activeTab.isSplit && root.paneIndex === 1 ? root.activeTab.splitPath : root.activeTab.currentPath).indexOf("trash:") !== -1)
    )

    function forceActiveFocus() {
        listView.forceActiveFocus();
    }

    function notifyFocus() {
        listView.forceActiveFocus();
        if (root.activeTab && root.activeTab.activePane !== root.paneIndex) {
            root.activeTab.activePane = root.paneIndex;
        }
    }

    property string typeAheadBuffer: ""

    Timer {
        id: typeAheadTimer
        interval: 800
        repeat: false
        onTriggered: {
            root.typeAheadBuffer = "";
        }
    }

    function handleTypeAhead(text) {
        if (!root.model || root.model.count === 0) return;
        typeAheadTimer.restart();

        let isSingleCharRepeat = (text.length === 1 && root.typeAheadBuffer.length === 1 && root.typeAheadBuffer.toLowerCase() === text.toLowerCase());

        let startIndex = 0;
        if (isSingleCharRepeat) {
            startIndex = listView.currentIndex + 1;
        } else {
            root.typeAheadBuffer += text;
        }

        let matchIdx = -1;
        if (root.model.findFirstIndexByPrefix) {
            matchIdx = root.model.findFirstIndexByPrefix(root.typeAheadBuffer, startIndex);
        }

        if (matchIdx !== -1) {
            listView.currentIndex = matchIdx;
            let item = root.model.get(matchIdx);
            if (item) {
                root.selectedPaths = [item.path];
                listView.positionViewAtIndex(matchIdx, ListView.Contain);
            }
        }
    }

    // caelestia's FolderContents fades the view out and back in when the
    // folder changes; the new folder fades in from a quick dip.
    SequentialAnimation {
        id: folderFade

        Anim {
            target: listView
            property: "opacity"
            to: 0
            type: Anim.FastEffects
        }
        Anim {
            target: listView
            property: "opacity"
            to: 1
            type: Anim.DefaultEffects
        }
    }

    Connections {
        target: root.model
        function onPathChanged() {
            folderFade.restart();
        }
    }

    signal openItem(var item)
    signal openItemInNewTab(var item)
    signal itemContextMenu(var item, real mouseX, real mouseY)
    signal blankContextMenu(real mouseX, real mouseY)
    signal filesDropped(var sourceFiles, string targetDir, real mouseX, real mouseY)

    // Background Drop Area
    DropArea {
        id: backgroundDropArea
        anchors.fill: parent
        z: 0

        onDropped: drop => {
            if (drop.hasUrls) {
                let urls = [];
                for (let i = 0; i < drop.urls.length; ++i) {
                    urls.push(FileUtils.toLocalFile(drop.urls[i]));
                }
                let destDir = root.activeTab ? root.activeTab.currentPath : "";
                let filtered = urls.filter(u => u !== destDir);
                if (filtered.length > 0 && destDir) {
                    let globalPos = mapToItem(null, drop.x, drop.y);
                    let mods = FileUtils.queryKeyboardModifiers();
                    if (mods & Qt.ShiftModifier && mods & Qt.ControlModifier) {
                        for (let i = 0; i < filtered.length; ++i) {
                            let linkName = filtered[i].substring(filtered[i].lastIndexOf('/') + 1);
                            FileOperations.createSymlink(filtered[i], destDir + "/" + linkName);
                        }
                    } else if (mods & Qt.ShiftModifier) {
                        FileOperations.moveFiles(filtered, destDir);
                    } else if (mods & Qt.ControlModifier) {
                        FileOperations.copyFiles(filtered, destDir);
                    } else {
                        root.filesDropped(filtered, destDir, globalPos.x, globalPos.y);
                    }
                    drop.accept();
                }
            }
        }
    }

    function isSelected(path) {
        return selectedPaths.indexOf(path) !== -1;
    }

    function toggleSelection(path) {
        let idx = selectedPaths.indexOf(path);
        let arr = selectedPaths.slice();
        if (idx === -1) {
            arr.push(path);
        } else {
            arr.splice(idx, 1);
        }
        selectedPaths = arr;
        listView.forceActiveFocus();
    }

    function selectSingle(path, index) {
        anchorIndex = index;
        listView.currentIndex = index;
        selectedPaths = [path];
        listView.forceActiveFocus();
    }

    function selectRange(targetIndex) {
        if (!root.model || root.model.count === 0) return;
        let start = anchorIndex !== -1 ? anchorIndex : (listView.currentIndex !== -1 ? listView.currentIndex : 0);
        let minIdx = Math.max(0, Math.min(start, targetIndex));
        let maxIdx = Math.min(root.model.count - 1, Math.max(start, targetIndex));
        let arr = [];
        for (let i = minIdx; i <= maxIdx; ++i) {
            let entry = root.model.get(i);
            if (entry) {
                arr.push(entry.path);
            }
        }
        selectedPaths = arr;
        listView.currentIndex = targetIndex;
        listView.forceActiveFocus();
    }

    function colWidth(key, fallback) {
        const stored = AppController.detailsColumnWidths[key];
        return stored !== undefined ? stored : fallback;
    }

    readonly property var columnSpecs: ({
        size: {
            label: qsTr("Size"),
            width: 100,
            sort: FileSystemModel.SortBySize
        },
        type: {
            label: qsTr("Type"),
            width: 150,
            sort: FileSystemModel.SortByType
        },
        date: {
            label: qsTr("Date Modified"),
            width: 140,
            sort: FileSystemModel.SortByDate,
            descendingFirst: true
        },
        perms: {
            label: qsTr("Permissions"),
            width: 90,
            sort: -1,
            muted: true
        },
        origPath: {
            label: root.isRecent ? qsTr("Location") : qsTr("Original Path"),
            width: 320,
            sort: -1
        },
        deleted: {
            label: qsTr("Deletion Time"),
            width: 180,
            sort: FileSystemModel.SortByDeleted,
            descendingFirst: true
        }
    })

    readonly property var activeColumns: {
        if (root.isTrash)
            return AppController.detailsColumnOrder.filter(key => key === "origPath" || key === "deleted");

        if (root.isRecent) {
            const shownRecent = {
                origPath: true,
                size: AppController.showSizeColumn,
                type: AppController.showTypeColumn,
                date: AppController.showDateColumn
            };
            return AppController.detailsColumnOrder.filter(key => shownRecent[key] === true);
        }

        const shown = {
            size: AppController.showSizeColumn,
            type: AppController.showTypeColumn,
            date: AppController.showDateColumn,
            perms: AppController.showPermissionsColumn
        };
        return AppController.detailsColumnOrder.filter(key => shown[key] === true);
    }

    property string dragKey: ""
    property int dropIndex: -1
    property real dropIndicatorX: 0

    function toggleSort(field, descendingFirst) {
        if (root.model.sortField === field) {
            root.model.sortOrder = root.model.sortOrder === Qt.AscendingOrder ? Qt.DescendingOrder : Qt.AscendingOrder;
        } else {
            root.model.sortField = field;
            root.model.sortOrder = descendingFirst ? Qt.DescendingOrder : Qt.AscendingOrder;
        }
    }

    function cellText(file, key) {
        if (!file)
            return "";
        switch (key) {
        case "size":
            return file.formattedSize;
        case "type":
            return file.mimeDescription;
        case "date":
            return file.formattedDate;
        case "perms":
            return file.permissions;
        case "origPath":
            return file.originalPath || "";
        case "deleted":
            return file.deletionTime || file.formattedDate;
        }
        return "";
    }

    function updateDropTarget(x) {
        const count = headerRepeater.count;
        let index = count;
        for (let i = 0; i < count; i++) {
            const item = headerRepeater.itemAt(i);
            if (item && x < item.x + item.width / 2) {
                index = i;
                break;
            }
        }
        root.dropIndex = index;

        const edge = headerRepeater.itemAt(index < count ? index : count - 1);
        if (edge)
            root.dropIndicatorX = headerRow.x + (index < count ? edge.x - Tokens.spacing.small / 2 : edge.x + edge.width);
    }

    function commitColumnDrag() {
        const columns = root.activeColumns;
        const from = columns.indexOf(root.dragKey);
        let to = root.dropIndex;
        if (from < 0 || to < 0)
            return;
        if (to > from)
            to -= 1;
        if (to === from)
            return;

        const reordered = columns.slice();
        reordered.splice(from, 1);
        reordered.splice(to, 0, root.dragKey);

        const stored = AppController.detailsColumnOrder.slice();
        const slots = [];
        for (let i = 0; i < stored.length; i++) {
            if (reordered.indexOf(stored[i]) >= 0)
                slots.push(i);
        }
        for (let i = 0; i < slots.length; i++)
            stored[slots[i]] = reordered[i];

        AppController.setDetailsColumnOrder(stored);
    }

    Flickable {
        id: hScroll

        z: 1
        anchors.fill: parent
        clip: true
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: Math.max(width, headerRow.implicitWidth + Tokens.padding.medium * 2 + Tokens.padding.small * 2)
        contentHeight: height

        ScrollBar.horizontal: StyledScrollBar {
            flickable: hScroll
        }

    ColumnLayout {
        x: Tokens.padding.small
        y: Tokens.padding.small
        width: hScroll.contentWidth - Tokens.padding.small * 2
        height: hScroll.height - Tokens.padding.small * 2
        spacing: Tokens.spacing.extraSmall

        // Header Row
        StyledRect {
            Layout.fillWidth: true
            implicitHeight: 36
            radius: Tokens.rounding.full
            color: Colours.tPalette.m3surfaceContainerHigh

            RowLayout {
                id: headerRow

                anchors.fill: parent
                anchors.leftMargin: Tokens.padding.medium
                anchors.rightMargin: Tokens.padding.medium
                spacing: Tokens.spacing.small

                // Name Column
                Item {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 120
                    implicitHeight: parent.height
                    clip: true

                    RowLayout {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        spacing: 4

                        StyledText {
                            Layout.fillWidth: true
                            text: qsTr("Name")
                            font: Tokens.font.label.medium
                            color: Colours.palette.m3onSurface
                            elide: Text.ElideRight
                        }

                        MaterialIcon {
                            visible: root.model.sortField === FileSystemModel.SortByName
                            text: root.model.sortOrder === Qt.AscendingOrder ? "arrow_upward" : "arrow_downward"
                            fontStyle: Tokens.font.icon.small
                            color: Colours.palette.m3primary
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.toggleSort(FileSystemModel.SortByName, false)
                    }
                }

                Repeater {
                    id: headerRepeater

                    model: root.activeColumns

                    delegate: Item {
                        id: headerCell

                        required property string modelData
                        readonly property var spec: root.columnSpecs[modelData]

                        Layout.preferredWidth: root.colWidth(modelData, spec.width)
                        implicitHeight: parent.height
                        opacity: root.dragKey === modelData ? 0.4 : 1

                        ColumnResizeHandle {
                            columnKey: headerCell.modelData
                            defaultWidth: headerCell.spec.width
                        }

                        RowLayout {
                            anchors.verticalCenter: parent.verticalCenter
                            anchors.left: parent.left
                            anchors.right: parent.right
                            spacing: 4

                            StyledText {
                                Layout.fillWidth: true
                                text: headerCell.spec.label
                                font: Tokens.font.label.medium
                                color: headerCell.spec.muted ? Colours.palette.m3onSurfaceVariant : Colours.palette.m3onSurface
                                elide: Text.ElideRight
                            }

                            MaterialIcon {
                                visible: headerCell.spec.sort >= 0 && root.model.sortField === headerCell.spec.sort
                                text: root.model.sortOrder === Qt.AscendingOrder ? "arrow_upward" : "arrow_downward"
                                fontStyle: Tokens.font.icon.small
                                color: Colours.palette.m3primary
                            }
                        }

                        MouseArea {
                            property real pressX: 0
                            property bool moved: false

                            anchors.fill: parent
                            cursorShape: moved ? Qt.ClosedHandCursor : Qt.PointingHandCursor

                            onPressed: event => {
                                pressX = event.x;
                                moved = false;
                            }

                            onPositionChanged: event => {
                                if (!pressed)
                                    return;
                                if (!moved && Math.abs(event.x - pressX) < 8)
                                    return;
                                moved = true;
                                root.dragKey = headerCell.modelData;
                                root.updateDropTarget(mapToItem(headerRow, event.x, 0).x);
                            }

                            onReleased: {
                                if (moved)
                                    root.commitColumnDrag();
                                else if (headerCell.spec.sort >= 0)
                                    root.toggleSort(headerCell.spec.sort, headerCell.spec.descendingFirst === true);
                                moved = false;
                                root.dragKey = "";
                            }

                            onCanceled: {
                                moved = false;
                                root.dragKey = "";
                            }
                        }
                    }
                }
            }

            Rectangle {
                visible: root.dragKey !== ""
                x: root.dropIndicatorX
                y: Tokens.padding.extraSmall
                width: 2
                height: parent.height - Tokens.padding.extraSmall * 2
                radius: width / 2
                color: Colours.palette.m3primary
                z: 10
            }
        }

        // Details List View
        VerticalFadeListView {
            id: listView

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            focus: true
            currentIndex: -1
            interactive: false
            boundsBehavior: Flickable.DragAndOvershootBounds
            maximumFlickVelocity: 5000

            WheelHandler {
                target: listView
                acceptedModifiers: Qt.NoModifier
                onWheel: event => {
                    const factor = AppController.scrollSpeed;
                    if (event.pixelDelta.y !== 0) {
                        const limit = Math.max(0, listView.contentHeight - listView.height);
                        listView.cancelFlick();
                        listView.contentY = Math.max(0, Math.min(limit, listView.contentY - event.pixelDelta.y * factor));
                        event.accepted = true;
                    } else if (event.angleDelta.y !== 0) {
                        listView.flick(0, event.angleDelta.y * 14 * factor);
                        event.accepted = true;
                    }
                }
            }

            displaced: Transition {
                NumberAnimation {
                    properties: "y"
                    duration: Tokens.anim.durations.expressiveFastSpatial
                    easing: Tokens.anim.expressiveFastSpatial
                }
            }
            move: Transition {
                NumberAnimation {
                    properties: "y"
                    duration: Tokens.anim.durations.expressiveFastSpatial
                    easing: Tokens.anim.expressiveFastSpatial
                }
            }

            Component.onCompleted: listView.forceActiveFocus()

            onCurrentIndexChanged: {
                if (currentIndex >= 0 && currentIndex < (root.model ? root.model.count : 0)) {
                    let entry = root.model.get(currentIndex);
                    if (entry && root.selectedPaths.length <= 1) {
                        root.selectedPaths = [entry.path];
                        root.anchorIndex = currentIndex;
                    }
                }
            }

            Keys.onEscapePressed: {
                // An open search closes first; the selection clears on the next Esc.
                if (typeof floatingDismiss !== "undefined" && floatingDismiss.dismissOne())
                    return;
                currentIndex = -1;
                root.selectedPaths = [];
            }
            Keys.onReturnPressed: if (root.currentItem) root.openItem(root.currentItem)
            Keys.onEnterPressed: if (root.currentItem) root.openItem(root.currentItem)
            Keys.onSpacePressed: if (root.currentItem && root.selectedPaths.length > 0 && (FileUtils.isImage(root.currentItem.path) || FileUtils.isVideo(root.currentItem.path)) && typeof mediaViewerModal !== "undefined" && mediaViewerModal) mediaViewerModal.openFile(root.currentItem.path, root.model)

            Keys.onPressed: event => {
                // F-Key Accelerators
                if (event.key === Qt.Key_F2) {
                    if (root.currentItem && typeof newItemModal !== "undefined" && newItemModal) {
                        newItemModal.title = qsTr("Rename");
                        newItemModal.icon = "drive_file_rename_outline";
                        newItemModal.targetRenamePath = root.currentItem.path;
                        newItemModal.initialText = FileUtils.baseName(root.currentItem.path);
                        newItemModal.expanded = true;
                        event.accepted = true;
                        return;
                    }
                } else if (event.key === Qt.Key_F4) {
                    let curDir = root.activeTab ? root.activeTab.currentPath : "";
                    if (curDir.length > 0) {
                        AppIntegration.openInTerminal(curDir);
                        event.accepted = true;
                        return;
                    }
                } else if (event.key === Qt.Key_F5) {
                    if (root.model) {
                        root.model.refresh();
                        event.accepted = true;
                        return;
                    }
                } else if (event.key === Qt.Key_F1) {
                    if (typeof previewPanel !== "undefined" && previewPanel) {
                        previewPanel.expanded = !previewPanel.expanded;
                        event.accepted = true;
                        return;
                    }
                } else if (event.key === Qt.Key_F3) {
                    if (root.activeTab) {
                        root.activeTab.isSplit = !root.activeTab.isSplit;
                        if (root.activeTab.isSplit && !root.activeTab.splitPath) {
                            root.activeTab.splitPath = root.activeTab.currentPath;
                        }
                        event.accepted = true;
                        return;
                    }
                }

                if (event.modifiers === Qt.NoModifier || event.modifiers === Qt.KeypadModifier) {
                    if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                        if (root.currentItem) {
                            root.openItem(root.currentItem);
                            event.accepted = true;
                            return;
                        }
                    } else if (event.key === Qt.Key_Down || (AppController.vimMotions && event.key === Qt.Key_J)) {
                        if (listView.currentIndex === -1 && root.model && root.model.count > 0) {
                            listView.currentIndex = 0;
                        } else if (listView.currentIndex < (root.model ? root.model.count - 1 : 0)) {
                            listView.currentIndex++;
                        }
                        event.accepted = true;
                        return;
                    } else if (event.key === Qt.Key_Up || (AppController.vimMotions && event.key === Qt.Key_K)) {
                        if (listView.currentIndex > 0) {
                            listView.currentIndex--;
                        } else if (listView.currentIndex === -1 && root.model && root.model.count > 0) {
                            listView.currentIndex = 0;
                        }
                        event.accepted = true;
                        return;
                    } else if (event.key === Qt.Key_Left || (AppController.vimMotions && event.key === Qt.Key_H)) {
                        if (root.activeTab) {
                            root.activeTab.goUp();
                        }
                        event.accepted = true;
                        return;
                    } else if (event.key === Qt.Key_Right || (AppController.vimMotions && event.key === Qt.Key_L)) {
                        if (root.currentItem) {
                            root.openItem(root.currentItem);
                        }
                        event.accepted = true;
                        return;
                    } else if (event.key === Qt.Key_Slash) {
                        if (typeof footerSearch !== "undefined" && footerSearch) {
                            footerSearch.open("");
                        }
                        event.accepted = true;
                        return;
                    } else if (event.key === Qt.Key_Backspace) {
                        if (root.model && root.model.isSearching && typeof footerSearch !== "undefined" && footerSearch) {
                            footerSearch.close();
                            event.accepted = true;
                            return;
                        }
                        if (root.activeTab) {
                            root.activeTab.goUp();
                        }
                        event.accepted = true;
                        return;
                    }
                }
                if ((event.modifiers === Qt.NoModifier || event.modifiers === Qt.ShiftModifier) && event.text.length > 0) {
                    let ch = event.text;
                    let code = ch.charCodeAt(0);
                    if (code >= 32 && ch !== ' ') {
                        // Typing filters the folder, as in caelestia-shell\'s file dialog.
                        if (typeof footerSearch !== "undefined" && footerSearch)
                            footerSearch.open(ch);
                        else
                            root.handleTypeAhead(ch);
                        event.accepted = true;
                        return;
                    }
                }
            }

            model: root.model

            delegate: StyledRect {
                id: rowItem

                required property int index
                required property var modelData

                readonly property bool isSelected: root.isSelected(modelData.path)
                // Reactive Cut state
                readonly property bool isCut: FileOperations.isCutOperation && FileOperations.clipboardFiles.indexOf(modelData.path) !== -1
                // Reactive Drag state
                readonly property bool isDragged: FileOperations.activeDragFiles.indexOf(modelData.path) !== -1
                // Unhidden hidden files visual distinction
                readonly property bool isHidden: rowItem.modelData ? (rowItem.modelData.isHidden || rowItem.modelData.name.startsWith('.')) : false

                width: listView.width
                implicitHeight: root.rowHeight

                // Rows are a connected list of tiles, as in caelestia's
                // Nexus: small inner corners, large ones at the list's ends,
                // and a selected row rounds out in primaryContainer.
                readonly property bool highlighted: isSelected || folderDropArea.containsDrag
                readonly property real cornerRadius: highlighted ? Tokens.rounding.large : Tokens.rounding.extraSmall
                readonly property real topRadius: index === 0 ? Tokens.rounding.large : cornerRadius
                readonly property real bottomRadius: index === listView.count - 1 ? Tokens.rounding.large : cornerRadius

                radius: 0
                color: "transparent"

                StyledRect {
                    id: tile

                    anchors.fill: parent
                    anchors.topMargin: 1
                    anchors.bottomMargin: 1
                    z: -1
                    color: folderDropArea.containsDrag ? Colours.palette.m3tertiaryContainer : rowItem.isSelected ? Colours.palette.m3primaryContainer : Colours.tPalette.m3surfaceContainer
                    topLeftRadius: rowItem.topRadius
                    topRightRadius: rowItem.topRadius
                    bottomLeftRadius: rowItem.bottomRadius
                    bottomRightRadius: rowItem.bottomRadius

                    Behavior on color {
                        CAnim {}
                    }
                    Behavior on topLeftRadius {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                    Behavior on topRightRadius {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                    Behavior on bottomLeftRadius {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                    Behavior on bottomRightRadius {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                }

                // Cut and dragged files are ghosted; hidden ones fade their
                // icon only, as caelestia does.
                opacity: isDragged ? 0.35 : (isCut ? 0.38 : 1.0)

                scale: folderDropArea.containsDrag ? 1.02 : 1.0
                Behavior on scale {
                    enabled: !bounceAnim.running
                    Anim { type: Anim.FastEffects }
                }

                Behavior on opacity {
                    Anim {
                        type: Anim.FastEffects
                    }
                }

                Connections {
                    target: root.model
                    function onFileModified(modifiedPath) {
                        if (rowItem.modelData && rowItem.modelData.path === modifiedPath) {
                            bounceAnim.restart();
                        }
                    }
                }

                SequentialAnimation {
                    id: bounceAnim
                    Anim {
                        target: rowItem
                        property: "scale"
                        to: 1.03
                        type: Anim.FastEffects
                    }
                    Anim {
                        target: rowItem
                        property: "scale"
                        to: 1.0
                        type: Anim.FastSpatial
                    }
                }


                DropArea {
                    id: folderDropArea
                    anchors.fill: parent
                    z: 1
                    enabled: rowItem.modelData ? rowItem.modelData.isDir : false

                    onDropped: drop => {
                        if (drop.hasUrls) {
                            let urls = [];
                            for (let i = 0; i < drop.urls.length; ++i) {
                                urls.push(FileUtils.toLocalFile(drop.urls[i]));
                            }
                            let destDir = rowItem.modelData.path;
                            let filtered = urls.filter(u => u !== destDir);
                            if (filtered.length > 0) {
                                let globalPos = mapToItem(null, drop.x, drop.y);
                                let mods = FileUtils.queryKeyboardModifiers();
                                if (mods & Qt.ShiftModifier && mods & Qt.ControlModifier) {
                                    for (let i = 0; i < filtered.length; ++i) {
                                        let linkName = filtered[i].substring(filtered[i].lastIndexOf('/') + 1);
                                        FileOperations.createSymlink(filtered[i], destDir + "/" + linkName);
                                    }
                                } else if (mods & Qt.ShiftModifier) {
                                    FileOperations.moveFiles(filtered, destDir);
                                } else if (mods & Qt.ControlModifier) {
                                    FileOperations.copyFiles(filtered, destDir);
                                } else {
                                    root.filesDropped(filtered, destDir, globalPos.x, globalPos.y);
                                }
                                drop.accept();
                            }
                        }
                    }
                }

                StateLayer {
                    id: rowHover
                    anchors.fill: parent
                    topLeftRadius: tile.topLeftRadius
                    topRightRadius: tile.topRightRadius
                    bottomLeftRadius: tile.bottomLeftRadius
                    bottomRightRadius: tile.bottomRightRadius
                    color: rowItem.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
                    stateOpacity: Colours.tty ? 0 : (containsMouse ? 0.08 : 0)
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton | Qt.BackButton | Qt.ForwardButton | Qt.ExtraButton1 | Qt.ExtraButton2

                    property real pressX: 0
                    property real pressY: 0
                    property bool isDragging: false
                    property bool forwarding: false

                    onPressed: mouse => {
                        root.notifyFocus();

                        if (mouse.button === Qt.MiddleButton) {

                            mouse.accepted = true;

                            return;

                        }
                        pressX = mouse.x;
                        pressY = mouse.y;
                        isDragging = false;
                        forwarding = false;
                        // An unselected item hands its drag over to the view so
                        // the view keeps scrolling or rubber-band selecting even
                        // when the gesture starts over an item. A selected item
                        // keeps the gesture so it can be dragged away.
                        if (!root.isSelected(rowItem.modelData.path)) {
                            const p = mapToItem(dragSelectArea, mouse.x, mouse.y);
                            if (dragSelectArea.insideContent(p.x, p.y)) {
                                dragSelectArea.beginGesture(p.x, p.y);
                                forwarding = true;
                            }
                        }
                    }

                    onPositionChanged: mouse => {
                        if (forwarding) {
                            const p = mapToItem(dragSelectArea, mouse.x, mouse.y);
                            dragSelectArea.updateGesture(p.x, p.y, mouse.buttons, mouse.modifiers);
                            return;
                        }
                        if (dragSelectArea.isSelecting) return;
                        if (mouse.buttons & Qt.LeftButton) {
                            let dx = mouse.x - pressX;
                            let dy = mouse.y - pressY;
                            if (!isDragging && (dx * dx + dy * dy) > 64) {
                                isDragging = true;
                                let paths = root.isSelected(rowItem.modelData.path) ? root.selectedPaths : [rowItem.modelData.path];
                                FileOperations.startNativeDrag(paths, 160, 110, 48);
                            }
                        }
                    }

                    onReleased: mouse => {
                        if (forwarding) {
                            dragSelectArea.endGesture();
                            forwarding = false;
                        }
                    }

                    onContainsMouseChanged: {
                        if (containsMouse && AppController.singleClick && !isDragging && !dragSelectArea.isSelecting) {
                            root.selectSingle(rowItem.modelData.path, rowItem.index);
                        }
                    }

                    onClicked: mouse => {
                        root.notifyFocus();
                        if (mouse.button === Qt.MiddleButton) {
                            if (modelData && modelData.isDir)
                                root.openItemInNewTab(modelData);
                            return;
                        }
                        if (isDragging || dragSelectArea.isSelecting) return;
                        if (dragSelectArea.wasSelecting || dragSelectArea.wasScrolling) {
                            dragSelectArea.wasSelecting = false;
                            dragSelectArea.wasScrolling = false;
                            return;
                        }
                        if (mouse.button === Qt.BackButton || mouse.button === Qt.ExtraButton1) {
                            if (root.activeTab && root.activeTab.canGoBack) root.activeTab.goBack();
                        } else if (mouse.button === Qt.ForwardButton || mouse.button === Qt.ExtraButton2) {
                            if (root.activeTab && root.activeTab.canGoForward) root.activeTab.goForward();
                        } else if (mouse.button === Qt.RightButton) {
                            if (!root.isSelected(rowItem.modelData.path)) {
                                root.selectSingle(rowItem.modelData.path, rowItem.index);
                            }
                            let globalPos = mapToItem(null, mouse.x, mouse.y);
                            root.itemContextMenu(rowItem.modelData, globalPos.x, globalPos.y);
                        } else {
                            if (mouse.modifiers & Qt.ShiftModifier) {
                                root.selectRange(rowItem.index);
                            } else if (mouse.modifiers & Qt.ControlModifier) {
                                root.toggleSelection(rowItem.modelData.path);
                                root.anchorIndex = rowItem.index;
                            } else {
                                if (AppController.singleClick) {
                                    root.openItem(rowItem.modelData);
                                } else {
                                    root.selectSingle(rowItem.modelData.path, rowItem.index);
                                }
                            }
                        }
                    }

                    onDoubleClicked: mouse => {
                        root.notifyFocus();
                        if (mouse.button === Qt.LeftButton && !AppController.singleClick) {
                            root.openItem(rowItem.modelData);
                        }
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Tokens.padding.medium
                    anchors.rightMargin: Tokens.padding.medium
                    spacing: Tokens.spacing.small

                    // Name + Icon + Symlink / Lock
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 120 + (AppController.expandableFolders ? 18 + Tokens.spacing.small : 0)
                        spacing: Tokens.spacing.small

                        Item {
                            visible: AppController.expandableFolders
                            implicitWidth: visible ? (rowItem.modelData ? rowItem.modelData.depth : 0) * Tokens.padding.medium : 0
                            implicitHeight: 1
                        }

                        Item {
                            visible: AppController.expandableFolders
                            implicitWidth: visible ? 18 : 0
                            implicitHeight: 18

                            MaterialIcon {
                                anchors.centerIn: parent
                                visible: rowItem.modelData ? rowItem.modelData.isDir : false
                                text: "chevron_right"
                                rotation: (rowItem.modelData && rowItem.modelData.expanded) ? 90 : 0
                                fontStyle: Tokens.font.icon.small
                                color: expandArea.containsMouse
                                    ? Colours.palette.m3onSurface
                                    : Colours.palette.m3onSurfaceVariant

                                Behavior on rotation {
                                    Anim {
                                        type: Anim.DefaultSpatial
                                    }
                                }
                            }

                            MouseArea {
                                id: expandArea

                                anchors.fill: parent
                                anchors.margins: -4
                                enabled: rowItem.modelData ? rowItem.modelData.isDir : false
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.model.toggleExpanded(rowItem.modelData.path)
                            }
                        }

                        Item {
                            implicitWidth: root.iconSize
                            implicitHeight: root.iconSize

                            CachingIconImage {
                                id: rowIcon
                                anchors.fill: parent
                                implicitSize: root.iconSize
                                opacity: rowItem.isHidden && !AppController.opaqueHidden ? 0.5 : 1

                                source: {
                                    const file = rowItem.modelData;
                                    if (!file) return "";
                                    if (file.hasThumbnail) {
                                        let t = file.lastModified ? file.lastModified.getTime() : file.size;
                                        return "image://thumb/" + file.path + "?t=" + t;
                                    } else {
                                        return file.iconSource;
                                    }
                                }
                            }

                            // Lock Indicator
                            MaterialIcon {
                                anchors.top: parent.top
                                anchors.left: parent.left
                                anchors.margins: -4
                                visible: rowItem.modelData ? rowItem.modelData.isReadOnly : false
                                text: "lock"
                                fontStyle: Tokens.font.icon.small
                                color: Colours.palette.m3error
                                z: 2
                            }

                            // Symlink Indicator
                            MaterialIcon {
                                anchors.bottom: parent.bottom
                                anchors.right: parent.right
                                anchors.margins: -3
                                visible: rowItem.modelData ? rowItem.modelData.isSymLink : false
                                text: "link"
                                fontStyle: Tokens.font.icon.small
                                color: Colours.palette.m3primary
                                z: 2
                            }
                        }

                        StyledText {
                            Layout.fillWidth: true
                            text: {
                                if (!rowItem.modelData) return ""
                                var name = rowItem.modelData.name
                                if (rowItem.modelData.isSymLink) name += " ↳"
                                return FileNameHelper.elideFileName(name, this, width, font)
                            }
                            color: rowItem.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
                            font: Tokens.font.body.small
                            elide: Text.ElideRight
                        }
                    }

                    Repeater {
                        model: root.activeColumns

                        delegate: StyledText {
                            required property string modelData

                            Layout.preferredWidth: root.colWidth(modelData, root.columnSpecs[modelData].width)
                            text: root.cellText(rowItem.modelData, modelData)
                            color: rowItem.isSelected ? Colours.palette.m3onPrimaryContainer : (modelData === "perms" ? Colours.palette.m3outline : Colours.palette.m3onSurfaceVariant)
                            font: modelData === "perms" ? Tokens.font.mono.small : Tokens.font.body.small
                            elide: modelData === "origPath" ? Text.ElideMiddle : Text.ElideRight
                        }
                    }
                }
            }
        }
    }
    }

    StyledScrollBar {
        id: verticalBar

        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        z: 2

        orientation: Qt.Vertical
        flickable: listView
        animatePosition: false
        size: listView.contentHeight > 0 ? Math.min(1, listView.height / listView.contentHeight) : 1
        position: listView.contentHeight > listView.height
            ? Math.max(0, Math.min(1 - size, listView.contentY / listView.contentHeight))
            : 0
    }


    // Background Mouse Area for Deselection, Context Menu on empty space, and Rubber Band Selection
    MouseArea {
        id: dragSelectArea
        anchors.fill: parent
        z: 0
        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.BackButton | Qt.ForwardButton | Qt.ExtraButton1 | Qt.ExtraButton2

        onWheel: wheel => {
            if (wheel.modifiers & Qt.ControlModifier) {
                if (wheel.angleDelta.y > 0) {
                    window.zoomLevel = Math.min(180, window.zoomLevel + 16);
                } else if (wheel.angleDelta.y < 0) {
                    window.zoomLevel = Math.max(48, window.zoomLevel - 16);
                }
                wheel.accepted = true;
            } else {
                const factor = AppController.scrollSpeed;
                if (wheel.pixelDelta.y !== 0) {
                    const limit = Math.max(0, listView.contentHeight - listView.height);
                    listView.cancelFlick();
                    listView.contentY = Math.max(0, Math.min(limit, listView.contentY - wheel.pixelDelta.y * factor));
                    wheel.accepted = true;
                } else if (wheel.angleDelta.y !== 0) {
                    listView.flick(0, wheel.angleDelta.y * 14 * factor);
                    wheel.accepted = true;
                }
            }
        }

        property real startX: 0
        property real startY: 0
        property real currentX: 0
        property real currentY: 0
        property real anchorContentY: 0
        property real lastContentY: 0
        property bool isSelecting: false
        property bool wasSelecting: false
        property bool isScrolling: false
        property bool wasScrolling: false
        property real scrollAnchorContentX: 0
        property real scrollAnchorContentY: 0

        // "Drag to Scroll" swaps the mouse buttons: when enabled the left
        // button pans the view and the right button rubber-band selects; when
        // disabled the left button selects and the right button pans.
        readonly property int selectButton: AppController.dragToScroll ? Qt.RightButton : Qt.LeftButton
        readonly property int scrollButton: AppController.dragToScroll ? Qt.LeftButton : Qt.RightButton

        // The list is nested inside the horizontal Flickable's ColumnLayout, so
        // listView.y is not in the drag area's coordinate space. Convert through
        // the item instead of mixing coordinate systems.
        readonly property real anchorViewY: mapFromItem(listView, 0, anchorContentY - listView.contentY).y

        function insideContent(px, py) {
            const p = mapToItem(listView, px, py);
            return p.x >= 0 && p.y >= 0 && p.x <= listView.width && p.y <= listView.height;
        }

        // Gesture handling is exposed as functions so the item delegates can
        // hand a drag over to the view when the pressed item is not selected.
        function beginGesture(x, y) {
            startX = x;
            startY = y;
            currentX = x;
            currentY = y;
            anchorContentY = mapToItem(listView, x, y).y + listView.contentY;
            lastContentY = listView.contentY;
            scrollAnchorContentX = listView.contentX;
            scrollAnchorContentY = listView.contentY;
            isSelecting = false;
            wasSelecting = false;
            isScrolling = false;
            wasScrolling = false;
        }

        function updateGesture(x, y, buttons, modifiers) {
            currentX = x;
            currentY = y;
            let dx = x - startX;
            let dy = y - startY;
            if (buttons & selectButton) {
                if (!isSelecting && (dx * dx + dy * dy) > 36) {
                    isSelecting = true;
                    wasSelecting = true;
                    if (!(modifiers & Qt.ControlModifier)) {
                        root.selectedPaths = [];
                        listView.currentIndex = -1;
                    }
                }
                if (isSelecting) {
                    updateRubberBandSelection();
                }
            } else if (buttons & scrollButton) {
                if (!isScrolling && (dx * dx + dy * dy) > 36) {
                    isScrolling = true;
                    wasScrolling = true;
                }
                if (isScrolling) {
                    const limit = Math.max(0, listView.contentHeight - listView.height);
                    listView.cancelFlick();
                    listView.contentY = Math.max(0, Math.min(limit, scrollAnchorContentY - dy));
                }
            }
        }

        function endGesture() {
            isSelecting = false;
            isScrolling = false;
        }

        onPressed: mouse => {
            if (!insideContent(mouse.x, mouse.y)) {
                mouse.accepted = false;
                return;
            }
            root.notifyFocus();
            beginGesture(mouse.x, mouse.y);
        }

        onPositionChanged: mouse => updateGesture(mouse.x, mouse.y, mouse.buttons, mouse.modifiers)

        onReleased: mouse => endGesture()

        onClicked: mouse => {
            if (wasSelecting) {
                wasSelecting = false;
                return;
            }
            if (wasScrolling) {
                wasScrolling = false;
                return;
            }
            if (mouse.button === Qt.BackButton || mouse.button === Qt.ExtraButton1) {
                if (root.activeTab && root.activeTab.canGoBack) root.activeTab.goBack();
            } else if (mouse.button === Qt.ForwardButton || mouse.button === Qt.ExtraButton2) {
                if (root.activeTab && root.activeTab.canGoForward) root.activeTab.goForward();
            } else if (mouse.button === Qt.RightButton) {
                let globalPos = mapToItem(null, mouse.x, mouse.y);
                root.blankContextMenu(globalPos.x, globalPos.y);
            } else if (mouse.button === Qt.LeftButton) {
                root.selectedPaths = [];
                listView.currentIndex = -1;
                root.anchorIndex = -1;
            }
        }

        function updateRubberBandSelection() {
            let cy = mapToItem(listView, currentX, currentY).y + listView.contentY;
            let ry = Math.min(anchorContentY, cy);
            let rh = Math.abs(cy - anchorContentY);

            let newlySelected = [];
            let total = root.model ? root.model.count : 0;
            for (let i = 0; i < total; ++i) {
                let iy = i * root.rowHeight;
                let ih = root.rowHeight;
                if (iy < ry + rh && iy + ih > ry) {
                    let entry = root.model.get(i);
                    if (entry) {
                        newlySelected.push(entry.path);
                    }
                }
            }
            root.selectedPaths = newlySelected;
        }

        Timer {
            running: dragSelectArea.isSelecting
            interval: 16
            repeat: true

            onTriggered: {
                const edge = 32;
                const top = dragSelectArea.mapFromItem(listView, 0, 0).y;
                const bottom = dragSelectArea.mapFromItem(listView, 0, listView.height).y;
                let delta = 0;
                if (dragSelectArea.currentY < top + edge)
                    delta = -Math.min(28, (top + edge - dragSelectArea.currentY) / 2);
                else if (dragSelectArea.currentY > bottom - edge)
                    delta = Math.min(28, (dragSelectArea.currentY - (bottom - edge)) / 2);

                if (delta !== 0) {
                    const limit = Math.max(0, listView.contentHeight - listView.height);
                    listView.contentY = Math.max(0, Math.min(limit, listView.contentY + delta));
                }

                if (listView.contentY !== dragSelectArea.lastContentY) {
                    dragSelectArea.lastContentY = listView.contentY;
                    dragSelectArea.updateRubberBandSelection();
                }
            }
        }
    }

    // Rubber Band Visual Rectangle
    Rectangle {
        z: 999
        visible: dragSelectArea.isSelecting
        x: Math.min(dragSelectArea.startX, dragSelectArea.currentX)
        y: Math.min(dragSelectArea.anchorViewY, dragSelectArea.currentY)
        width: Math.abs(dragSelectArea.currentX - dragSelectArea.startX)
        height: Math.abs(dragSelectArea.currentY - dragSelectArea.anchorViewY)
        color: Qt.alpha(Colours.palette.m3primary, 0.18)
        border.color: Colours.palette.m3primary
        border.width: 1.5
        radius: Tokens.rounding.extraSmall
    }
}
