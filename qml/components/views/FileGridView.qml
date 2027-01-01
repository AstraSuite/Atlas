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
    property int paneIndex: 0
    property real zoomSize: 80
    readonly property int labelLines: Math.max(2, Math.min(4, Math.round(2 + (zoomSize - 48) / 60)))
    readonly property int labelHeight: Math.ceil(labelMetrics.height) * labelLines
    readonly property int iconPadding: Math.max(6, Math.round(zoomSize * 0.1))

    FontMetrics {
        id: labelMetrics
        font: Tokens.font.body.small
    }

    // Lays out candidate labels so long names can be shortened while keeping
    // their extension visible.
    StyledText {
        id: labelMeasure
        visible: false
        font: Tokens.font.body.small
        wrapMode: Text.Wrap
        elide: Text.ElideRight
    }

    property int currentIndex: view.currentIndex
    readonly property var currentItem: {
        if (view.currentIndex >= 0 && root.model && view.currentIndex < root.model.count) {
            return root.model.get(view.currentIndex);
        }
        if (selectedPaths.length > 0 && root.model) {
            let idx = root.model.indexOfPath(selectedPaths[0]);
            if (idx >= 0) return root.model.get(idx);
        }
        if (view.currentItem && view.currentItem.modelData) {
            return view.currentItem.modelData;
        }
        return null;
    }
    property var selectedPaths: []
    property int anchorIndex: -1

    function forceActiveFocus() {
        view.forceActiveFocus();
    }

    function notifyFocus() {
        view.forceActiveFocus();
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
            startIndex = view.currentIndex + 1;
        } else {
            root.typeAheadBuffer += text;
        }

        let matchIdx = -1;
        if (root.model.findFirstIndexByPrefix) {
            matchIdx = root.model.findFirstIndexByPrefix(root.typeAheadBuffer, startIndex);
        }

        if (matchIdx !== -1) {
            view.currentIndex = matchIdx;
            let item = root.model.get(matchIdx);
            if (item) {
                root.selectedPaths = [item.path];
                view.positionViewAtIndex(matchIdx, GridView.Contain);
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
        view.forceActiveFocus();
    }

    function selectSingle(path, index) {
        anchorIndex = index;
        view.currentIndex = index;
        selectedPaths = [path];
        view.forceActiveFocus();
    }

    function selectRange(targetIndex) {
        if (!root.model || root.model.count === 0) return;
        let start = anchorIndex !== -1 ? anchorIndex : (view.currentIndex !== -1 ? view.currentIndex : 0);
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
        view.currentIndex = targetIndex;
        view.forceActiveFocus();
    }

    // caelestia-shell's FolderContents: a VerticalFadeFlickable holding a
    // LazyGridView, whose springs move every file to its new cell when the
    // column count changes (resizing the window) and fade files in and out.
    VerticalFadeFlickable {
        id: view
        z: 1

        // What GridView gave the rest of this file, on top of the lazy grid.
        property int currentIndex: -1
        readonly property Item currentItem: currentIndex >= 0 && grid.count >= 0 ? grid.itemAtIndex(currentIndex) : null
        readonly property int columns: Math.max(1, grid.resolvedColumns)
        readonly property int count: root.model ? root.model.count : 0

        function moveCurrentIndexLeft(): void {
            currentIndex = Math.max(0, currentIndex - 1);
        }
        function moveCurrentIndexRight(): void {
            currentIndex = Math.min(count - 1, currentIndex + 1);
        }
        function moveCurrentIndexUp(): void {
            if (currentIndex - columns >= 0)
                currentIndex -= columns;
        }
        function moveCurrentIndexDown(): void {
            if (currentIndex + columns < count)
                currentIndex += columns;
            else if (Math.floor(currentIndex / columns) < Math.floor((count - 1) / columns))
                currentIndex = count - 1;
        }
        // Scrolls just enough to show the cell (GridView.Contain).
        function positionViewAtIndex(index: int, mode: int): void {
            if (index < 0)
                return;
            const top = Math.floor(index / columns) * cellHeight;
            const limit = Math.max(0, contentHeight - height);
            if (top < contentY)
                contentY = Math.max(0, top);
            else if (top + cellHeight > contentY + height)
                contentY = Math.min(limit, top + cellHeight - height);
        }


        anchors.fill: parent
        anchors.margins: Tokens.padding.extraSmall + Tokens.padding.medium
        anchors.rightMargin: 0

        rightMargin: Tokens.padding.extraSmall + Tokens.padding.medium

        // Exact uniform cell dimensions
        property real cellWidth: Math.max(144, root.zoomSize + 48)
        property real cellHeight: root.iconPadding * 2 + root.zoomSize + root.labelHeight + 12

        contentWidth: width - rightMargin
        contentHeight: grid.implicitHeight

        clip: true
        focus: true
        interactive: false
        boundsBehavior: Flickable.DragAndOvershootBounds
        maximumFlickVelocity: 5000

        WheelHandler {
            target: view
            acceptedModifiers: Qt.NoModifier
            onWheel: event => {
                const factor = AppController.scrollSpeed;
                if (event.pixelDelta.y !== 0) {
                    const limit = Math.max(0, view.contentHeight - view.height);
                    view.cancelFlick();
                    view.contentY = Math.max(0, Math.min(limit, view.contentY - event.pixelDelta.y * factor));
                    event.accepted = true;
                } else if (event.angleDelta.y !== 0) {
                    view.flick(0, event.angleDelta.y * 14 * factor);
                    event.accepted = true;
                }
            }
        }

        Component.onCompleted: view.forceActiveFocus()

        // caelestia's FolderContents fades the view out and back in when the
        // folder changes. Atlas's model switches at once, so the new folder
        // fades in from the quick dip.
        SequentialAnimation {
            id: folderFade

            Anim {
                target: view
                property: "opacity"
                to: 0
                type: Anim.FastEffects
            }
            Anim {
                target: view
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

        onCurrentIndexChanged: {
            // GridView kept its current item in view; do the same.
            Qt.callLater(() => view.positionViewAtIndex(view.currentIndex, 0));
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
                    if (view.currentIndex === -1 && root.model && root.model.count > 0) {
                        view.currentIndex = 0;
                    } else {
                        view.moveCurrentIndexLeft();
                    }
                    event.accepted = true;
                    return;
                } else if (event.key === Qt.Key_Down || (AppController.vimMotions && event.key === Qt.Key_J)) {
                    if (view.currentIndex === -1 && root.model && root.model.count > 0) {
                        view.currentIndex = 0;
                    } else {
                        view.moveCurrentIndexDown();
                    }
                    event.accepted = true;
                    return;
                } else if (event.key === Qt.Key_Up || (AppController.vimMotions && event.key === Qt.Key_K)) {
                    if (view.currentIndex === -1 && root.model && root.model.count > 0) {
                        view.currentIndex = 0;
                    } else {
                        view.moveCurrentIndexUp();
                    }
                    event.accepted = true;
                    return;
                } else if (event.key === Qt.Key_Right || (AppController.vimMotions && event.key === Qt.Key_L)) {
                    if (view.currentIndex === -1 && root.model && root.model.count > 0) {
                        view.currentIndex = 0;
                    } else {
                        view.moveCurrentIndexRight();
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

        ScrollBar.vertical: StyledScrollBar {
            flickable: view
        }

        LazyGridView {
            id: grid

            anchors.left: parent.left
            anchors.right: parent.right
            implicitHeight: contentHeight

            cellWidth: view.cellWidth
            removeDuration: Tokens.anim.durations.expressiveDefaultEffects

            useCustomViewport: true
            viewport: Qt.rect(0, view.contentY, width, view.height)

            model: root.model

            FrameAnimation {
                running: grid.animating
                onTriggered: grid.step(frameTime)
            }

            delegate: Item {
                id: delegateContainer

                required property int index
                required property var modelData

                width: view.cellWidth
                implicitHeight: view.cellHeight

                opacity: LazyGridView.adding || LazyGridView.removing ? 0 : 1

                Behavior on opacity {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }

                readonly property bool isSelected: root.isSelected(modelData.path)
                // Reactive Cut state: updates instantly on clipboard change
                readonly property bool isCut: FileOperations.isCutOperation && FileOperations.clipboardFiles.indexOf(modelData.path) !== -1
                // Reactive Drag state: indicates items currently in flight
                readonly property bool isDragged: FileOperations.activeDragFiles.indexOf(modelData.path) !== -1
                // Unhidden hidden files visual distinction
                readonly property bool isHidden: delegateContainer.modelData ? (delegateContainer.modelData.isHidden || delegateContainer.modelData.name.startsWith('.')) : false

                // Drop Area for Folders
                DropArea {
                    id: folderDropArea
                    anchors.fill: parent
                    z: 1
                    enabled: delegateContainer.modelData ? delegateContainer.modelData.isDir : false

                    onDropped: drop => {
                        if (drop.hasUrls) {
                            let urls = [];
                            for (let i = 0; i < drop.urls.length; ++i) {
                                urls.push(FileUtils.toLocalFile(drop.urls[i]));
                            }
                            let destDir = delegateContainer.modelData.path;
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

                // Uniform Card Highlight Size
                // caelestia-shell's FileEntry: the selection is a
                // primaryContainer card that grows out to the cell's edges.
                StyledRect {
                    id: selectionCard
                    anchors.fill: parent
                    anchors.margins: delegateContainer.isSelected || folderDropArea.containsDrag ? 0 : Tokens.padding.medium
                    radius: Tokens.rounding.largeIncreased
                    color: Qt.alpha(folderDropArea.containsDrag ? Colours.palette.m3tertiaryContainer : Colours.palette.m3primaryContainer, delegateContainer.isSelected || folderDropArea.containsDrag ? 1 : 0)

                    Behavior on anchors.margins {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                }

                Item {
                    id: itemCard
                    anchors.fill: parent

                    readonly property real radius: Tokens.rounding.largeIncreased

                    // Cut and dragged files are ghosted; hidden ones fade
                    // their icon only, as caelestia does.
                    opacity: delegateContainer.isDragged ? 0.35 : (delegateContainer.isCut ? 0.38 : 1.0)

                    Behavior on opacity {
                        Anim {
                            type: Anim.FastEffects
                        }
                    }

                    // Grow when a drag hovers a folder.
                    scale: folderDropArea.containsDrag ? 1.08 : 1.0

                    Behavior on scale {
                        enabled: !modifiedBounceAnim.running
                        Anim { type: Anim.FastEffects }
                    }

                    Connections {
                        target: root.model
                        function onFileModified(modifiedPath) {
                            if (delegateContainer.modelData && delegateContainer.modelData.path === modifiedPath) {
                                modifiedBounceAnim.restart();
                            }
                        }
                    }

                    SequentialAnimation {
                        id: modifiedBounceAnim
                        Anim {
                            target: itemCard
                            property: "scale"
                            to: 1.14
                            type: Anim.FastEffects
                        }
                        Anim {
                            target: itemCard
                            property: "scale"
                            to: 1.0
                            type: Anim.FastSpatial
                        }
                    }


                    // caelestia's StateLayer is the file's hover, ripple and
                    // click area.
                    StateLayer {
                        id: itemHover
                        anchors.fill: parent
                        radius: itemCard.radius
                        color: delegateContainer.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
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
                            if (!root.isSelected(delegateContainer.modelData.path)) {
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
                                    let paths = root.isSelected(delegateContainer.modelData.path) ? root.selectedPaths : [delegateContainer.modelData.path];
                                    FileOperations.startNativeDrag(paths, itemCard.width, itemCard.height, root.zoomSize);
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
                                root.selectSingle(delegateContainer.modelData.path, delegateContainer.index);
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
                                if (!root.isSelected(delegateContainer.modelData.path)) {
                                    root.selectSingle(delegateContainer.modelData.path, delegateContainer.index);
                                }
                                let globalPos = mapToItem(null, mouse.x, mouse.y);
                                root.itemContextMenu(delegateContainer.modelData, globalPos.x, globalPos.y);
                            } else {
                                if (mouse.modifiers & Qt.ShiftModifier) {
                                    root.selectRange(delegateContainer.index);
                                } else if (mouse.modifiers & Qt.ControlModifier) {
                                    root.toggleSelection(delegateContainer.modelData.path);
                                    root.anchorIndex = delegateContainer.index;
                                } else {
                                    if (AppController.singleClick) {
                                        root.openItem(delegateContainer.modelData);
                                    } else {
                                        root.selectSingle(delegateContainer.modelData.path, delegateContainer.index);
                                    }
                                }
                            }
                        }

                        onDoubleClicked: mouse => {
                            root.notifyFocus();
                            if (mouse.button === Qt.LeftButton && !AppController.singleClick) {
                                root.openItem(delegateContainer.modelData);
                            }
                        }
                    }

                    Item {
                        id: iconContainer
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top
                        anchors.topMargin: root.iconPadding
                        width: root.zoomSize
                        height: root.zoomSize

                        CachingIconImage {
                            id: icon
                            anchors.fill: parent
                            implicitSize: root.zoomSize
                            opacity: delegateContainer.isHidden && !AppController.opaqueHidden ? 0.5 : 1

                            source: {
                                const file = delegateContainer.modelData;
                                if (!file) return "";
                                if (file.hasThumbnail) {
                                    let t = file.lastModified ? file.lastModified.getTime() : file.size;
                                    return "image://thumb/" + file.path + "?t=" + t;
                                } else {
                                    return file.iconSource;
                                }
                            }
                        }

                        // Lock Indicator Badge
                        StyledRect {
                            anchors.top: parent.top
                            anchors.left: parent.left
                            implicitWidth: 20
                            implicitHeight: 20
                            radius: Tokens.rounding.full
                            color: Qt.alpha(Colours.palette.m3surface, 0.9)
                            visible: delegateContainer.modelData ? delegateContainer.modelData.isReadOnly : false
                            z: 5

                            MaterialIcon {
                                anchors.centerIn: parent
                                text: "lock"
                                fontStyle: Tokens.font.icon.small
                                color: Colours.palette.m3error
                            }
                        }

                        // Symlink Indicator Badge
                        StyledRect {
                            anchors.bottom: parent.bottom
                            anchors.right: parent.right
                            implicitWidth: 20
                            implicitHeight: 20
                            radius: Tokens.rounding.full
                            color: Qt.alpha(Colours.palette.m3surface, 0.9)
                            visible: delegateContainer.modelData ? delegateContainer.modelData.isSymLink : false
                            z: 5

                            MaterialIcon {
                                anchors.centerIn: parent
                                text: "link"
                                fontStyle: Tokens.font.icon.small
                                color: Colours.palette.m3primary
                            }
                        }
                    }

                    StyledText {
                        id: name

                        anchors.top: iconContainer.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.topMargin: 4
                        anchors.leftMargin: 4
                        anchors.rightMargin: 4
                        anchors.bottomMargin: root.iconPadding

                        readonly property string fullName: delegateContainer.modelData ? delegateContainer.modelData.name : ""
                        readonly property int maxLines: root.labelLines

                        // Measured imperatively: a binding would read back the
                        // measuring label it writes to and loop.
                        function relabel() {
                            text = FileNameHelper.elideWrappedFileName(fullName, labelMeasure, width, maxLines);
                        }

                        text: fullName
                        color: delegateContainer.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
                        font: Tokens.font.body.small
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignTop
                        elide: Text.ElideRight
                        maximumLineCount: maxLines
                        wrapMode: Text.Wrap

                        onFullNameChanged: relabel()
                        onWidthChanged: relabel()
                        onMaxLinesChanged: relabel()
                        Component.onCompleted: Qt.callLater(relabel)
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
                if (wheel.pixelDelta.y !== 0) {
                    const limit = Math.max(0, view.contentHeight - view.height);
                    view.cancelFlick();
                    view.contentY = Math.max(0, Math.min(limit, view.contentY - wheel.pixelDelta.y * factor));
                    wheel.accepted = true;
                } else if (wheel.angleDelta.y !== 0) {
                    view.flick(0, wheel.angleDelta.y * 14 * factor);
                    wheel.accepted = true;
                }
            }
        }

        property real startX: 0
        property real startY: 0
        property real currentX: 0
        property real currentY: 0
        property real anchorContentX: 0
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

        readonly property real anchorViewX: anchorContentX + view.x - view.contentX
        readonly property real anchorViewY: anchorContentY + view.y - view.contentY

        function insideContent(px, py) {
            const p = mapToItem(view, px, py);
            return p.x >= 0 && p.y >= 0 && p.x <= view.width && p.y <= view.height;
        }

        // Gesture handling is exposed as functions so the item delegates can
        // hand a drag over to the view when the pressed item is not selected.
        function beginGesture(x, y) {
            startX = x;
            startY = y;
            currentX = x;
            currentY = y;
            anchorContentX = x - view.x + view.contentX;
            anchorContentY = y - view.y + view.contentY;
            lastContentY = view.contentY;
            scrollAnchorContentX = view.contentX;
            scrollAnchorContentY = view.contentY;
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
                        view.currentIndex = -1;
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
                    const limit = Math.max(0, view.contentHeight - view.height);
                    view.cancelFlick();
                    view.contentY = Math.max(0, Math.min(limit, scrollAnchorContentY - dy));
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
                view.currentIndex = -1;
                root.anchorIndex = -1;
            }
        }

        function updateRubberBandSelection() {
            let cx = currentX - view.x + view.contentX;
            let cy = currentY - view.y + view.contentY;
            let rx = Math.min(anchorContentX, cx);
            let ry = Math.min(anchorContentY, cy);
            let rw = Math.abs(cx - anchorContentX);
            let rh = Math.abs(cy - anchorContentY);

            // GridView lays items out inside (width - leftMargin - rightMargin),
            // so the same inset must be applied when mapping indices to cells.
            let cols = Math.max(1, Math.floor((view.width - view.leftMargin - view.rightMargin) / view.cellWidth));
            let newlySelected = [];
            let total = root.model ? root.model.count : 0;
            for (let i = 0; i < total; ++i) {
                let col = i % cols;
                let row = Math.floor(i / cols);
                let ix = col * view.cellWidth;
                let iy = row * view.cellHeight;
                let iw = view.cellWidth;
                let ih = view.cellHeight;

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
                const top = view.y;
                const bottom = view.y + view.height;
                let delta = 0;
                if (dragSelectArea.currentY < top + edge)
                    delta = -Math.min(28, (top + edge - dragSelectArea.currentY) / 2);
                else if (dragSelectArea.currentY > bottom - edge)
                    delta = Math.min(28, (dragSelectArea.currentY - (bottom - edge)) / 2);

                if (delta !== 0) {
                    const limit = Math.max(0, view.contentHeight - view.height);
                    view.contentY = Math.max(0, Math.min(limit, view.contentY + delta));
                }

                if (view.contentY !== dragSelectArea.lastContentY) {
                    dragSelectArea.lastContentY = view.contentY;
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
        y: Math.min(dragSelectArea.anchorViewY, dragSelectArea.currentY)
        width: Math.abs(dragSelectArea.currentX - dragSelectArea.anchorViewX)
        height: Math.abs(dragSelectArea.currentY - dragSelectArea.anchorViewY)
        color: Qt.alpha(Colours.palette.m3primary, 0.18)
        border.color: Colours.palette.m3primary
        border.width: 1.5
        radius: Tokens.rounding.extraSmall
    }
}
