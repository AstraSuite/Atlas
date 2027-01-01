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
    readonly property int iconSize: Math.max(16, Math.min(64, Math.round(20 * zoomSize / 80)))
    property int paneIndex: 0
    property int currentIndex: gridView.currentIndex
    readonly property var currentItem: {
        if (gridView.currentIndex >= 0 && root.model && gridView.currentIndex < root.model.count) {
            return root.model.get(gridView.currentIndex);
        }
        if (selectedPaths.length > 0 && root.model) {
            let idx = root.model.indexOfPath(selectedPaths[0]);
            if (idx >= 0) return root.model.get(idx);
        }
        if (gridView.currentItem && gridView.currentItem.modelData) {
            return gridView.currentItem.modelData;
        }
        return null;
    }
    property var selectedPaths: []
    property int anchorIndex: -1

    function forceActiveFocus() {
        gridView.forceActiveFocus();
    }

    function notifyFocus() {
        gridView.forceActiveFocus();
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
            startIndex = gridView.currentIndex + 1;
        } else {
            root.typeAheadBuffer += text;
        }

        let matchIdx = -1;
        if (root.model.findFirstIndexByPrefix) {
            matchIdx = root.model.findFirstIndexByPrefix(root.typeAheadBuffer, startIndex);
        }

        if (matchIdx !== -1) {
            gridView.currentIndex = matchIdx;
            let item = root.model.get(matchIdx);
            if (item) {
                root.selectedPaths = [item.path];
                gridView.positionViewAtIndex(matchIdx, GridView.Contain);
            }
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
        gridView.forceActiveFocus();
    }

    function selectSingle(path, index) {
        anchorIndex = index;
        gridView.currentIndex = index;
        selectedPaths = [path];
        gridView.forceActiveFocus();
    }

    function selectRange(targetIndex) {
        if (!root.model || root.model.count === 0) return;
        let start = anchorIndex !== -1 ? anchorIndex : (gridView.currentIndex !== -1 ? gridView.currentIndex : 0);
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
        gridView.currentIndex = targetIndex;
        gridView.forceActiveFocus();
    }

    // caelestia's FolderContents fades the view out and back in when the
    // folder changes; the new folder fades in from a quick dip.
    SequentialAnimation {
        id: folderFade

        Anim {
            target: gridView
            property: "opacity"
            to: 0
            type: Anim.FastEffects
        }
        Anim {
            target: gridView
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

    GridView {
        id: gridView
        z: 1

        anchors.fill: parent
        anchors.margins: Tokens.padding.small
        anchors.bottomMargin: 0

        bottomMargin: Tokens.padding.small

        cellWidth: Math.max(220, 200 + root.iconSize)
        cellHeight: root.iconSize + 22
        flow: GridView.FlowTopToBottom
        clip: true
        focus: true
        currentIndex: -1
        interactive: false
        boundsBehavior: Flickable.DragAndOvershootBounds
        maximumFlickVelocity: 5000

        WheelHandler {
            target: gridView
            acceptedModifiers: Qt.NoModifier
            onWheel: event => {
                const factor = AppController.scrollSpeed;
                const pixels = event.pixelDelta.x !== 0 ? event.pixelDelta.x : event.pixelDelta.y;
                if (pixels !== 0) {
                    const limit = Math.max(0, gridView.contentWidth - gridView.width);
                    gridView.cancelFlick();
                    gridView.contentX = Math.max(0, Math.min(limit, gridView.contentX - pixels * factor));
                    event.accepted = true;
                } else {
                    const angle = event.angleDelta.y !== 0 ? event.angleDelta.y : event.angleDelta.x;
                    if (angle !== 0) {
                        gridView.flick(angle * 14 * factor, 0);
                        event.accepted = true;
                    }
                }
            }
        }

        displaced: Transition {
            NumberAnimation {
                properties: "x,y"
                duration: Tokens.anim.durations.expressiveFastSpatial
                easing: Tokens.anim.expressiveFastSpatial
            }
        }
        move: Transition {
            NumberAnimation {
                properties: "x,y"
                duration: Tokens.anim.durations.expressiveFastSpatial
                easing: Tokens.anim.expressiveFastSpatial
            }
        }

        Component.onCompleted: gridView.forceActiveFocus()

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
                } else if (event.key === Qt.Key_Left || (AppController.vimMotions && event.key === Qt.Key_H)) {
                    if (gridView.currentIndex === -1 && root.model && root.model.count > 0) {
                        gridView.currentIndex = 0;
                    } else {
                        gridView.moveCurrentIndexLeft();
                    }
                    event.accepted = true;
                    return;
                } else if (event.key === Qt.Key_Down || (AppController.vimMotions && event.key === Qt.Key_J)) {
                    if (gridView.currentIndex === -1 && root.model && root.model.count > 0) {
                        gridView.currentIndex = 0;
                    } else {
                        gridView.moveCurrentIndexDown();
                    }
                    event.accepted = true;
                    return;
                } else if (event.key === Qt.Key_Up || (AppController.vimMotions && event.key === Qt.Key_K)) {
                    if (gridView.currentIndex === -1 && root.model && root.model.count > 0) {
                        gridView.currentIndex = 0;
                    } else {
                        gridView.moveCurrentIndexUp();
                    }
                    event.accepted = true;
                    return;
                } else if (event.key === Qt.Key_Right || (AppController.vimMotions && event.key === Qt.Key_L)) {
                    if (gridView.currentIndex === -1 && root.model && root.model.count > 0) {
                        gridView.currentIndex = 0;
                    } else {
                        gridView.moveCurrentIndexRight();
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
                        event.accepted = true;
                        return;
                    }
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

        ScrollBar.horizontal: StyledScrollBar {
            flickable: gridView
        }

        model: root.model

        delegate: Item {
            id: compDelegate

            required property int index
            required property var modelData

            width: gridView.cellWidth
            height: gridView.cellHeight

            readonly property bool isSelected: root.isSelected(modelData.path)
            // Reactive Cut state
            readonly property bool isCut: FileOperations.isCutOperation && FileOperations.clipboardFiles.indexOf(modelData.path) !== -1
            // Reactive Drag state
            readonly property bool isDragged: FileOperations.activeDragFiles.indexOf(modelData.path) !== -1
            // Unhidden hidden files visual distinction
            readonly property bool isHidden: compDelegate.modelData ? (compDelegate.modelData.isHidden || compDelegate.modelData.name.startsWith('.')) : false

            // Drop Area for Folders
            DropArea {
                id: folderDropArea
                anchors.fill: parent
                z: 1
                enabled: compDelegate.modelData ? compDelegate.modelData.isDir : false

                onDropped: drop => {
                    if (drop.hasUrls) {
                        let urls = [];
                        for (let i = 0; i < drop.urls.length; ++i) {
                            urls.push(FileUtils.toLocalFile(drop.urls[i]));
                        }
                        let destDir = compDelegate.modelData.path;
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

            StyledRect {
                id: compCard
                anchors.centerIn: parent
                width: parent.width - 6
                height: parent.height - 4

                // Each file is a surfaceContainer tile, as caelestia's
                // Nexus rows are; a selected one rounds into a
                // primaryContainer pill.
                radius: compDelegate.isSelected || folderDropArea.containsDrag ? Tokens.rounding.full : Tokens.rounding.medium
                color: folderDropArea.containsDrag ? Colours.palette.m3tertiaryContainer : compDelegate.isSelected ? Colours.palette.m3primaryContainer : Colours.tPalette.m3surfaceContainer

                Behavior on radius {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }

                Behavior on color {
                    CAnim {}
                }

                // Cut and dragged files are ghosted; hidden ones fade their
                // icon only, as caelestia does.
                opacity: compDelegate.isDragged ? 0.35 : (compDelegate.isCut ? 0.38 : 1.0)

                // Scale up when dragging over folder
                scale: folderDropArea.containsDrag ? 1.05 : 1.0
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
                        if (compDelegate.modelData && compDelegate.modelData.path === modifiedPath) {
                            bounceAnim.restart();
                        }
                    }
                }

                SequentialAnimation {
                    id: bounceAnim
                    Anim {
                        target: compCard
                        property: "scale"
                        to: 1.08
                        type: Anim.FastEffects
                    }
                    Anim {
                        target: compCard
                        property: "scale"
                        to: 1.0
                        type: Anim.FastSpatial
                    }
                }


                StateLayer {
                    id: compHover
                    anchors.fill: parent
                    radius: compCard.radius
                    color: compDelegate.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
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
                        if (!root.isSelected(compDelegate.modelData.path)) {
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
                                let paths = root.isSelected(compDelegate.modelData.path) ? root.selectedPaths : [compDelegate.modelData.path];
                                FileOperations.startNativeDrag(paths, 180, 50, 24);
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
                            root.selectSingle(compDelegate.modelData.path, compDelegate.index);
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
                            if (!root.isSelected(compDelegate.modelData.path)) {
                                root.selectSingle(compDelegate.modelData.path, compDelegate.index);
                            }
                            let globalPos = mapToItem(null, mouse.x, mouse.y);
                            root.itemContextMenu(compDelegate.modelData, globalPos.x, globalPos.y);
                        } else {
                            if (mouse.modifiers & Qt.ShiftModifier) {
                                root.selectRange(compDelegate.index);
                            } else if (mouse.modifiers & Qt.ControlModifier) {
                                root.toggleSelection(compDelegate.modelData.path);
                                root.anchorIndex = compDelegate.index;
                            } else {
                                if (AppController.singleClick) {
                                    root.openItem(compDelegate.modelData);
                                } else {
                                    root.selectSingle(compDelegate.modelData.path, compDelegate.index);
                                }
                            }
                        }
                    }

                    onDoubleClicked: mouse => {
                        root.notifyFocus();
                        if (mouse.button === Qt.LeftButton && !AppController.singleClick) {
                            root.openItem(compDelegate.modelData);
                        }
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Tokens.padding.small
                    anchors.rightMargin: Tokens.padding.small
                    spacing: Tokens.spacing.small

                    Item {
                        implicitWidth: root.iconSize
                        implicitHeight: root.iconSize

                        CachingIconImage {
                            anchors.fill: parent
                            implicitSize: root.iconSize
                            opacity: compDelegate.isHidden && !AppController.opaqueHidden ? 0.5 : 1

                            source: {
                                const file = compDelegate.modelData;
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
                            visible: compDelegate.modelData ? compDelegate.modelData.isReadOnly : false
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
                            visible: compDelegate.modelData ? compDelegate.modelData.isSymLink : false
                            text: "link"
                            fontStyle: Tokens.font.icon.small
                            color: Colours.palette.m3primary
                            z: 2
                        }
                    }

                    StyledText {
                        Layout.fillWidth: true
                        text: {
                            if (!compDelegate.modelData) return ""
                            var name = compDelegate.modelData.name
                            return FileNameHelper.elideFileName(name, this, width, font)
                        }
                        color: compDelegate.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
                        font: Tokens.font.body.small
                        elide: Text.ElideRight
                    }
                }
            }
        }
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
                const pixels = wheel.pixelDelta.x !== 0 ? wheel.pixelDelta.x : wheel.pixelDelta.y;
                if (pixels !== 0) {
                    const limit = Math.max(0, gridView.contentWidth - gridView.width);
                    gridView.cancelFlick();
                    gridView.contentX = Math.max(0, Math.min(limit, gridView.contentX - pixels * factor));
                    wheel.accepted = true;
                } else {
                    const angle = wheel.angleDelta.y !== 0 ? wheel.angleDelta.y : wheel.angleDelta.x;
                    if (angle !== 0) {
                        gridView.flick(angle * 14 * factor, 0);
                        wheel.accepted = true;
                    }
                }
            }
        }

        property real startX: 0
        property real startY: 0
        property real currentX: 0
        property real currentY: 0
        property real anchorContentX: 0
        property real lastContentX: 0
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

        readonly property real anchorViewX: anchorContentX + gridView.x - gridView.contentX

        function insideContent(px, py) {
            const p = mapToItem(gridView, px, py);
            return p.x >= 0 && p.y >= 0 && p.x <= gridView.width && p.y <= gridView.height;
        }

        // Gesture handling is exposed as functions so the item delegates can
        // hand a drag over to the view when the pressed item is not selected.
        function beginGesture(x, y) {
            startX = x;
            startY = y;
            currentX = x;
            currentY = y;
            anchorContentX = x - gridView.x + gridView.contentX;
            lastContentX = gridView.contentX;
            scrollAnchorContentX = gridView.contentX;
            scrollAnchorContentY = gridView.contentY;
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
                        gridView.currentIndex = -1;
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
                    const limit = Math.max(0, gridView.contentWidth - gridView.width);
                    gridView.cancelFlick();
                    gridView.contentX = Math.max(0, Math.min(limit, scrollAnchorContentX - dx));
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
                gridView.currentIndex = -1;
                root.anchorIndex = -1;
            }
        }

        function updateRubberBandSelection() {
            let cx = currentX - gridView.x + gridView.contentX;
            let rx = Math.min(anchorContentX, cx);
            let ry = Math.min(startY, currentY) - gridView.y;
            let rw = Math.abs(cx - anchorContentX);
            let rh = Math.abs(currentY - startY);

            // GridView lays items out inside (height - topMargin - bottomMargin),
            // so the same inset must be applied when mapping indices to cells.
            let rows = Math.max(1, Math.floor((gridView.height - gridView.topMargin - gridView.bottomMargin) / gridView.cellHeight));
            let newlySelected = [];
            let total = root.model ? root.model.count : 0;
            for (let i = 0; i < total; ++i) {
                let col = Math.floor(i / rows);
                let row = i % rows;
                let ix = col * gridView.cellWidth;
                let iy = row * gridView.cellHeight;
                let iw = gridView.cellWidth;
                let ih = gridView.cellHeight;

                if (ix < rx + rw && ix + iw > rx && iy < ry + rh && iy + ih > ry) {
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
                const left = gridView.x;
                const right = gridView.x + gridView.width;
                let delta = 0;
                if (dragSelectArea.currentX < left + edge)
                    delta = -Math.min(28, (left + edge - dragSelectArea.currentX) / 2);
                else if (dragSelectArea.currentX > right - edge)
                    delta = Math.min(28, (dragSelectArea.currentX - (right - edge)) / 2);

                if (delta !== 0) {
                    const limit = Math.max(0, gridView.contentWidth - gridView.width);
                    gridView.contentX = Math.max(0, Math.min(limit, gridView.contentX + delta));
                }

                if (gridView.contentX !== dragSelectArea.lastContentX) {
                    dragSelectArea.lastContentX = gridView.contentX;
                    dragSelectArea.updateRubberBandSelection();
                }
            }
        }
    }

    // Rubber Band Visual Rectangle
    Rectangle {
        z: 999
        visible: dragSelectArea.isSelecting
        x: Math.min(dragSelectArea.anchorViewX, dragSelectArea.currentX)
        y: Math.min(dragSelectArea.startY, dragSelectArea.currentY)
        width: Math.abs(dragSelectArea.currentX - dragSelectArea.anchorViewX)
        height: Math.abs(dragSelectArea.currentY - dragSelectArea.startY)
        color: Qt.alpha(Colours.palette.m3primary, 0.18)
        border.color: Colours.palette.m3primary
        border.width: 1.5
        radius: Tokens.rounding.extraSmall
    }
}
