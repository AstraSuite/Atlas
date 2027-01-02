import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

StyledRect {
    id: root

    required property var activeTab
    property real zoomSize: 80
    property string searchQuery: ""
    property bool searchSubfolders: false
    // Glob patterns to list files by (the file chooser's file types); folders always show.
    property var nameFilters: []
    readonly property bool isSplit: activeTab && activeTab.isSplit
    readonly property int activePane: activeTab ? activeTab.activePane : 0
    property real splitRatio: 0.5

    property alias mainViewLoader: mainViewLoader
    property alias splitViewLoader: splitViewLoader

    readonly property var currentSelectedPath: {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (loader && loader.item) {
            if (loader.item.selectedPaths && loader.item.selectedPaths.length > 0) {
                return loader.item.selectedPaths[0];
            }
            if (loader.item.currentItem) {
                return loader.item.currentItem.path;
            }
        }
        if (!activeTab) return "";
        return (isSplit && activePane === 1) ? activeTab.splitPath : activeTab.currentPath;
    }
    readonly property var selectedPaths: {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (loader && loader.item && loader.item.selectedPaths) {
            return loader.item.selectedPaths;
        }
        return [];
    }
    readonly property var activeModel: (isSplit && activePane === 1) ? splitModel : mainModel

    property bool applyingDirectoryView: false

    function applyDirectoryView() {
        if (!AppController.directorySpecificViews || !root.activeTab)
            return;

        const stored = AppController.directoryView(root.activeTab.currentPath);
        const known = stored && stored.viewMode !== undefined;

        root.applyingDirectoryView = true;
        root.activeTab.viewMode = known ? stored.viewMode : AppController.defaultViewMode;
        mainModel.sortField = known ? stored.sortField : AppController.defaultSortField;
        mainModel.sortOrder = known ? stored.sortOrder
                                    : (AppController.defaultSortOrder === 0 ? Qt.AscendingOrder : Qt.DescendingOrder);
        root.applyingDirectoryView = false;
    }

    function rememberDirectoryView() {
        if (!AppController.directorySpecificViews || root.applyingDirectoryView || !root.activeTab)
            return;
        AppController.rememberDirectoryView(root.activeTab.currentPath,
                                            root.activeTab.viewMode,
                                            mainModel.sortField,
                                            mainModel.sortOrder);
    }

    Connections {
        target: root.activeTab
        function onCurrentPathChanged() { root.applyDirectoryView(); }
        function onViewModeChanged() {
            root.rememberDirectoryView();
            if (root.activeTab && root.activeTab.viewMode !== 1) {
                if (mainModel) mainModel.collapseAll();
                if (splitModel) splitModel.collapseAll();
            }
        }
    }

    Connections {
        target: mainModel
        function onSortFieldChanged() { root.rememberDirectoryView(); }
        function onSortOrderChanged() { root.rememberDirectoryView(); }
    }

    Connections {
        target: AppController
        function onExpandableFoldersChanged() {
            if (AppController.expandableFolders)
                return;
            if (mainModel) mainModel.collapseAll();
            if (splitModel) splitModel.collapseAll();
        }

        function onFolderItemCountChanged() {
            if (mainModel) mainModel.refresh();
            if (splitModel) splitModel.refresh();
        }

        function onDefaultSortFieldChanged() {
            if (mainModel) mainModel.sortField = AppController.defaultSortField;
            if (splitModel) splitModel.sortField = AppController.defaultSortField;
        }
        function onDefaultSortOrderChanged() {
            const order = AppController.defaultSortOrder === 0 ? Qt.AscendingOrder : Qt.DescendingOrder;
            if (mainModel) mainModel.sortOrder = order;
            if (splitModel) splitModel.sortOrder = order;
        }
        function onDateFormatChanged() {
            if (mainModel) mainModel.refresh();
            if (splitModel) splitModel.refresh();
        }
        function onThumbnailsEnabledChanged() {
            if (mainModel) mainModel.refresh();
            if (splitModel) splitModel.refresh();
        }
        function onThumbnailMaxMbChanged() {
            if (mainModel) mainModel.refresh();
            if (splitModel) splitModel.refresh();
        }
    }

    signal itemContextMenu(var item, real mouseX, real mouseY)
    signal blankContextMenu(real mouseX, real mouseY)
    signal filesDropped(var sources, string destDir, real mouseX, real mouseY)
    signal createNewFolder()
    signal createNewFile()
    signal itemOpened(var item, int pane)
    signal itemOpenedInNewTab(var item)

    // Outside TTY the window frame's cutout is the view's edge: nothing here
    // paints, or a second rounded outline shows inside the first.
    color: Colours.tty ? Colours.tPalette.m3surfaceContainer : "transparent"

    // Where the gap between the panes is, in this item's coordinates: the
    // window frame fills it, so each pane reads as a container of its own.
    readonly property real dividerX: panes.x + pane1.width
    readonly property real dividerWidth: resizer.width
    readonly property bool resizing: resizeMouse.pressed

    Item {
        id: panes

        anchors.fill: parent
        anchors.margins: Colours.tty ? Tokens.padding.extraSmall : 0
        // room for the TTY boxes' titles, which rise above their top edge
        anchors.topMargin: Colours.tty ? 12 : Tokens.padding.extraSmall

        // Left / Main Pane
        StyledRect {
            id: pane1
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: root.isSplit ? Math.max(120, Math.min(parent.width - 120, (parent.width - resizer.width) * root.splitRatio)) : parent.width

            // Eases when splitting and unsplitting, follows a drag directly.
            Behavior on width {
                enabled: !resizeMouse.pressed
                Anim {
                    type: Anim.DefaultSpatial
                }
            }

            radius: Tokens.rounding.largeIncreased
            color: Colours.tty ? Colours.tPalette.m3surface : "transparent"
            clip: true

            // Active Pane Low-Profile Top Accent Bar
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 2
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                height: 3
                radius: 1.5
                color: Colours.palette.m3primary
                visible: root.isSplit && root.activePane === 0 && !Colours.tty
                z: 20
                opacity: 0.95
            }

            FileSystemModel {
                id: mainModel
                nameFilters: root.nameFilters
                path: root.activeTab ? root.activeTab.currentPath : ""
                searchQuery: (root.isSplit && root.activePane === 1) ? "" : root.searchQuery
                searchSubfolders: root.searchSubfolders
                showHidden: AppController.showHidden
                caseSensitiveSort: AppController.caseSensitiveSort
                showDirsFirst: AppController.showDirsFirst

                Component.onCompleted: {
                    sortField = AppController.defaultSortField;
                    sortOrder = AppController.defaultSortOrder === 0 ? Qt.AscendingOrder : Qt.DescendingOrder;
                }
            }

            Loader {
                id: mainViewLoader
                anchors.fill: parent

                sourceComponent: {
                    let mode = root.activeTab ? root.activeTab.viewMode : 0;
                    if (mode === 1) return detailsComp;
                    if (mode === 2) return compactComp;
                    return gridComp;
                }
            }

            // Nexus-Style Empty State
            LoadingOverlay {
                active: mainModel.isLoading
            }

            EmptyStateView {
                visible: mainModel.count === 0 && !mainModel.isLoading
                path: root.activeTab ? root.activeTab.currentPath : ""
                isSearching: mainModel.isSearching
                errorString: mainModel.errorString
                searchQuery: (root.isSplit && root.activePane === 1) ? "" : root.searchQuery
                onCreateFolder: {
                    if (root.activeTab) root.activeTab.activePane = 0;
                    root.createNewFolder();
                }
                onCreateFile: {
                    if (root.activeTab) root.activeTab.activePane = 0;
                    root.createNewFile();
                }
            }
        }

        // Resizable Splitter Divider Bar
        Item {
            id: resizer
            visible: root.isSplit
            anchors.left: pane1.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: Tokens.padding.medium
            z: 20

            // A grip that shows on hover, on the frame between the panes.
            StyledRect {
                anchors.centerIn: parent
                width: 4
                height: 48
                radius: Tokens.rounding.full
                color: Colours.palette.m3outline
                opacity: resizeMouse.containsMouse || resizeMouse.pressed ? 1 : 0

                Behavior on opacity {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }
            }

            MouseArea {
                id: resizeMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.SizeHorCursor

                property real startMouseX: 0
                property real startRatio: 0.5

                onPressed: mouse => {
                    startMouseX = mouse.x;
                    startRatio = root.splitRatio;
                }

                onPositionChanged: mouse => {
                    if (pressed) {
                        let totalW = root.width - resizer.width - Tokens.padding.extraSmall * 2;
                        if (totalW > 200) {
                            let currentPos = pane1.width + (mouse.x - startMouseX);
                            let newRatio = currentPos / totalW;
                            root.splitRatio = Math.max(0.15, Math.min(0.85, newRatio));
                        }
                    }
                }
            }
        }

        // Right / Secondary Pane
        StyledRect {
            id: pane2
            visible: root.isSplit
            anchors.left: resizer.right
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom

            radius: Tokens.rounding.largeIncreased
            color: Colours.tty ? Colours.tPalette.m3surface : "transparent"
            clip: true

            // Active Pane Low-Profile Top Accent Bar
            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 2
                anchors.leftMargin: 12
                anchors.rightMargin: 12
                height: 3
                radius: 1.5
                color: Colours.palette.m3primary
                visible: root.isSplit && root.activePane === 1 && !Colours.tty
                z: 20
                opacity: 0.95
            }

            FileSystemModel {
                id: splitModel
                nameFilters: root.nameFilters
                path: (root.activeTab && root.activeTab.splitPath) ? root.activeTab.splitPath : ""
                searchQuery: (root.isSplit && root.activePane === 1) ? root.searchQuery : ""
                searchSubfolders: root.searchSubfolders
                showHidden: AppController.showHidden
                caseSensitiveSort: AppController.caseSensitiveSort
                showDirsFirst: AppController.showDirsFirst

                Component.onCompleted: {
                    sortField = AppController.defaultSortField;
                    sortOrder = AppController.defaultSortOrder === 0 ? Qt.AscendingOrder : Qt.DescendingOrder;
                }
            }

            Loader {
                id: splitViewLoader
                anchors.fill: parent

                sourceComponent: {
                    let mode = root.activeTab ? root.activeTab.viewMode : 0;
                    if (mode === 1) return splitDetailsComp;
                    if (mode === 2) return splitCompactComp;
                    return splitGridComp;
                }
            }

            // Secondary Empty State
            LoadingOverlay {
                active: splitModel.isLoading
            }

            EmptyStateView {
                visible: splitModel.count === 0 && !splitModel.isLoading
                path: (root.activeTab && root.activeTab.splitPath) ? root.activeTab.splitPath : ""
                isSearching: splitModel.isSearching
                errorString: splitModel.errorString
                searchQuery: (root.isSplit && root.activePane === 1) ? root.searchQuery : ""
                onCreateFolder: {
                    if (root.activeTab) root.activeTab.activePane = 1;
                    root.createNewFolder();
                }
                onCreateFile: {
                    if (root.activeTab) root.activeTab.activePane = 1;
                    root.createNewFile();
                }
            }
        }

        // TTY: each pane is a box titled with its folder; the focused one
        // has the brighter edge and the cursor
        TtyBox {
            x: pane1.x
            y: pane1.y
            width: pane1.width
            height: pane1.height
            z: 30
            title: root.activeTab ? FileUtils.shortenHome(root.activeTab.currentPath) : ""
            focused: !root.isSplit || root.activePane === 0
        }

        TtyBox {
            x: pane2.x
            y: pane2.y
            width: pane2.width
            height: pane2.height
            z: 30
            visible: Colours.tty && root.isSplit
            title: root.activeTab ? FileUtils.shortenHome(root.activeTab.splitPath) : ""
            focused: root.activePane === 1
        }
    }

    // Left Pane Components
    Component {
        id: gridComp
        FileGridView {
            model: mainModel
            activeTab: root.activeTab
            paneIndex: 0
            zoomSize: root.zoomSize
            onOpenItem: item => root.handleOpen(item, 0)
            onOpenItemInNewTab: item => root.itemOpenedInNewTab(item)
            onItemContextMenu: (item, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.itemContextMenu(item, x, y);
            }
            onBlankContextMenu: (x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.blankContextMenu(x, y);
            }
            onFilesDropped: (sources, destDir, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.filesDropped(sources, destDir, x, y);
            }
        }
    }

    Component {
        id: detailsComp
        FileDetailsView {
            model: mainModel
            zoomSize: root.zoomSize
            activeTab: root.activeTab
            paneIndex: 0
            onOpenItem: item => root.handleOpen(item, 0)
            onOpenItemInNewTab: item => root.itemOpenedInNewTab(item)
            onItemContextMenu: (item, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.itemContextMenu(item, x, y);
            }
            onBlankContextMenu: (x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.blankContextMenu(x, y);
            }
            onFilesDropped: (sources, destDir, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.filesDropped(sources, destDir, x, y);
            }
        }
    }

    Component {
        id: compactComp
        FileCompactView {
            model: mainModel
            zoomSize: root.zoomSize
            activeTab: root.activeTab
            paneIndex: 0
            onOpenItem: item => root.handleOpen(item, 0)
            onOpenItemInNewTab: item => root.itemOpenedInNewTab(item)
            onItemContextMenu: (item, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.itemContextMenu(item, x, y);
            }
            onBlankContextMenu: (x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.blankContextMenu(x, y);
            }
            onFilesDropped: (sources, destDir, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 0;
                root.filesDropped(sources, destDir, x, y);
            }
        }
    }

    // Right Pane Components
    Component {
        id: splitGridComp
        FileGridView {
            model: splitModel
            activeTab: root.activeTab
            paneIndex: 1
            zoomSize: root.zoomSize
            onOpenItem: item => root.handleOpen(item, 1)
            onOpenItemInNewTab: item => root.itemOpenedInNewTab(item)
            onItemContextMenu: (item, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.itemContextMenu(item, x, y);
            }
            onBlankContextMenu: (x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.blankContextMenu(x, y);
            }
            onFilesDropped: (sources, destDir, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.filesDropped(sources, destDir, x, y);
            }
        }
    }

    Component {
        id: splitDetailsComp
        FileDetailsView {
            model: splitModel
            zoomSize: root.zoomSize
            activeTab: root.activeTab
            paneIndex: 1
            onOpenItem: item => root.handleOpen(item, 1)
            onOpenItemInNewTab: item => root.itemOpenedInNewTab(item)
            onItemContextMenu: (item, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.itemContextMenu(item, x, y);
            }
            onBlankContextMenu: (x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.blankContextMenu(x, y);
            }
            onFilesDropped: (sources, destDir, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.filesDropped(sources, destDir, x, y);
            }
        }
    }

    Component {
        id: splitCompactComp
        FileCompactView {
            model: splitModel
            zoomSize: root.zoomSize
            activeTab: root.activeTab
            paneIndex: 1
            onOpenItem: item => root.handleOpen(item, 1)
            onOpenItemInNewTab: item => root.itemOpenedInNewTab(item)
            onItemContextMenu: (item, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.itemContextMenu(item, x, y);
            }
            onBlankContextMenu: (x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.blankContextMenu(x, y);
            }
            onFilesDropped: (sources, destDir, x, y) => {
                if (root.activeTab) root.activeTab.activePane = 1;
                root.filesDropped(sources, destDir, x, y);
            }
        }
    }

    function handleOpen(item, pane) {
        if (root.activeTab) root.activeTab.activePane = pane;
        if (!item) return;
        if ((pane === 1 ? splitModel : mainModel).isLoading) return;
        if (item.isDir) {
            if (pane === 1) {
                root.activeTab.splitPath = item.path;
            } else {
                root.activeTab.currentPath = item.path;
            }
        } else {
            root.itemOpened(item, pane);
        }
    }

    function selectAll() {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (activeModel && loader && loader.item) {
            let all = [];
            for (let i = 0; i < activeModel.count; ++i) {
                let e = activeModel.get(i);
                if (e) all.push(e.path);
            }
            loader.item.selectedPaths = all;
        }
    }

    function clearSelection() {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (loader && loader.item) {
            loader.item.selectedPaths = [];
        }
    }

    function selectByPattern(pattern) {
        const trimmed = (pattern || "").trim();
        if (trimmed.length === 0)
            return;

        const escaped = trimmed.replace(/[.+^${}()|[\]\\]/g, "\\$&")
                               .replace(/\*/g, ".*")
                               .replace(/\?/g, ".");
        let matcher;
        try {
            matcher = new RegExp("^" + escaped + "$", "i");
        } catch (e) {
            return;
        }

        const loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (!activeModel || !loader || !loader.item)
            return;

        let matched = [];
        for (let i = 0; i < activeModel.count; ++i) {
            const e = activeModel.get(i);
            if (e && matcher.test(e.name))
                matched.push(e.path);
        }
        loader.item.selectedPaths = matched;
    }

    function invertSelection() {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (activeModel && loader && loader.item) {
            let cur = loader.item.selectedPaths;
            let inverted = [];
            for (let i = 0; i < activeModel.count; ++i) {
                let e = activeModel.get(i);
                if (e && cur.indexOf(e.path) === -1) {
                    inverted.push(e.path);
                }
            }
            loader.item.selectedPaths = inverted;
        }
    }

    function focusActiveView() {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (loader && loader.item) {
            loader.item.forceActiveFocus();
        }
    }

    // Select the first entry of the active view and give it keyboard focus.
    // Used when search hands control back to the results list.
    function selectFirstResult() {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (!activeModel || !loader || !loader.item)
            return;
        let view = loader.item;
        view.forceActiveFocus();
        if (activeModel.count === 0 || !view.selectSingle)
            return;
        let entry = activeModel.get(0);
        if (entry)
            view.selectSingle(entry.path, 0);
    }

    // Step the active view's selection by delta, staying within bounds.
    function stepSelection(delta) {
        let loader = (isSplit && activePane === 1) ? splitViewLoader : mainViewLoader;
        if (!activeModel || !loader || !loader.item)
            return;
        let view = loader.item;
        view.forceActiveFocus();
        if (activeModel.count === 0 || !view.selectSingle)
            return;
        let current = view.currentIndex;
        let next = current < 0
                 ? (delta > 0 ? 0 : activeModel.count - 1)
                 : Math.max(0, Math.min(activeModel.count - 1, current + delta));
        if (next === current)
            return;
        let entry = activeModel.get(next);
        if (entry)
            view.selectSingle(entry.path, next);
    }

    Component.onCompleted: {
        focusActiveView();
    }
}
