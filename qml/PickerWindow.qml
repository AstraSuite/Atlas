pragma ComponentBehavior: Bound

// atlas --pick: choosing files for another program in the file manager's own
// sidebar, address bar, views and status bar, with caelestia-shell's file
// dialog buttons (file types, Select, Cancel) at the end of the status bar.
// The buttons are adapted from caelestia-shell (30089ef7,
// components/filedialog/DialogButtons.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts

Controls.ApplicationWindow {
    id: window

    // The views read the zoom off the window, as in the file manager.
    property real zoomLevel: 80

    readonly property bool save: Picker.mode === "save"
    readonly property bool folderMode: Picker.mode === "folder"
    readonly property string cwd: TabManager.currentTab ? TabManager.currentTab.currentPath : ""

    // The selected files and folders, as the model's entries.
    readonly property var selectedEntries: {
        const m = splitContainer.activeModel;
        const out = [];
        if (!m)
            return out;
        for (const path of splitContainer.selectedPaths) {
            const idx = m.indexOfPath(path);
            if (idx >= 0)
                out.push(m.get(idx));
        }
        return out;
    }

    // The paths accepting would return, or [] when it can't yet.
    readonly property var choice: {
        if (save) {
            const name = nameField.text;
            if (name.length === 0 || name.indexOf("/") !== -1)
                return [];
            return [(cwd === "/" ? "" : cwd) + "/" + name];
        }
        if (folderMode) {
            const dirs = selectedEntries.filter(e => e.isDir);
            return [dirs.length === 1 ? dirs[0].path : cwd];
        }
        const files = selectedEntries.filter(e => !e.isDir).map(e => e.path);
        return Picker.multiple ? files : files.slice(-1);
    }
    readonly property bool replacing: save && choice.length > 0 && Picker.exists(choice[0])

    readonly property string confirmLabel: {
        if (Picker.acceptLabel.length > 0)
            return Picker.acceptLabel;
        if (save)
            return replacing ? qsTr("Replace") : qsTr("Save");
        return qsTr("Select");
    }

    function accept(): void {
        if (choice.length > 0)
            Picker.accept(choice);
    }

    // Double-click or Enter on a file (folders are opened by the view).
    function openItem(item): void {
        if (save) {
            selectName(item.name);
            nameField.forceActiveFocus();
        } else if (!folderMode) {
            Picker.accept([item.path]);
        }
    }

    // The name, with the part before the extension selected to type over.
    function selectName(name: string): void {
        nameField.text = name;
        const dot = name.indexOf(".");
        nameField.select(0, dot > 0 ? dot : name.length);
    }

    title: {
        if (Picker.title.length > 0)
            return Picker.title;
        if (save)
            return qsTr("Save File");
        if (folderMode)
            return qsTr("Choose a Folder");
        return Picker.multiple ? qsTr("Open Files") : qsTr("Open File");
    }

    visible: true
    width: Math.min(1060, Screen.desktopAvailableWidth * 0.9)
    height: Math.min(680, Screen.desktopAvailableHeight * 0.9)
    minimumWidth: Math.min(720, Screen.desktopAvailableWidth)
    minimumHeight: Math.min(420, Screen.desktopAvailableHeight)
    color: Colours.tty ? Colours.tPalette.m3surfaceContainerLowest : Colours.tPalette.m3surface

    onZoomLevelChanged: AppController.iconZoomLevel = Math.round(zoomLevel)
    // Closing the window is cancelling.
    onClosing: Picker.cancel()

    Component.onCompleted: {
        zoomLevel = AppController.iconZoomLevel;
        if (save) {
            if (Picker.suggestedName)
                selectName(Picker.suggestedName);
            nameField.forceActiveFocus();
        } else {
            splitContainer.focusActiveView();
        }
    }

    // Saving: picking a file puts its name in the field, to save over it.
    Connections {
        target: splitContainer

        function onSelectedPathsChanged(): void {
            if (!window.save || window.selectedEntries.length !== 1)
                return;
            const entry = window.selectedEntries[0];
            if (!entry.isDir)
                window.selectName(entry.name);
        }
    }

    Item {
        anchors.fill: parent

        // The file manager's frame: sidebar, address bar and footer sit on one
        // surfaceContainer blob, and the file view is cut out of it.
        Item {
            anchors.fill: parent
            visible: !Colours.tty
            opacity: blobGroup.color.a
            layer.enabled: true

            BlobGroup {
                id: blobGroup

                smoothing: Tokens.rounding.largeIncreased
                color: Colours.tPalette.m3surfaceContainer

                Behavior on color {
                    CAnim {}
                }
            }

            BlobInvertedRect {
                anchors.fill: parent
                group: blobGroup
                radius: Tokens.rounding.largeIncreased

                borderLeft: sidebar.width
                borderRight: previewPanel.width > 0 ? previewPanel.width : Tokens.padding.small
                borderTop: navBar.height
                borderBottom: footer.height
            }

            BlobRect {
                id: searchBg

                x: sidebar.width + searchWrapper.x + footerSearch.x - Tokens.padding.large
                anchors.bottom: parent.bottom
                anchors.bottomMargin: footer.height - (searchWrapper.open ? 0 : searchWrapper.realHeight + 5)

                implicitWidth: footerSearch.width + Tokens.padding.large * 2
                implicitHeight: searchWrapper.realHeight
                group: blobGroup
                radius: Tokens.rounding.largeIncreased
                deformScale: 0.00003

                Behavior on anchors.bottomMargin {
                    Anim {}
                }
            }
        }

        RowLayout {
            anchors.fill: parent
            spacing: 0

            PlacesSidebar {
                id: sidebar

                Layout.fillHeight: true
                z: 1
                activeTab: TabManager.currentTab
            }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 0

                NavigationBar {
                    id: navBar

                    Layout.fillWidth: true
                    z: (navBar.isEditingPath && navBar.showSuggestions) ? 500 : 10
                    activeTab: TabManager.currentTab
                    picker: true
                    previewOpen: previewPanel.expanded
                    onTogglePreview: previewPanel.expanded = !previewPanel.expanded
                    onReload: {
                        if (splitContainer.activeModel)
                            splitContainer.activeModel.refresh();
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    SplitViewContainer {
                        id: splitContainer

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        activeTab: TabManager.currentTab
                        zoomSize: window.zoomLevel
                        nameFilters: Picker.patterns
                        // The address bar's subfolder search wins over the footer filter.
                        searchQuery: navBar.deepQuery.length > 0 ? navBar.deepQuery : footerSearch.text
                        searchSubfolders: navBar.deepQuery.length > 0

                        onItemOpened: (item, pane) => window.openItem(item)
                    }

                    PreviewPanel {
                        id: previewPanel

                        Layout.fillHeight: true
                        targetPath: splitContainer.currentSelectedPath
                    }
                }

                // caelestia-shell's footer search, as in the file manager.
                Item {
                    id: searchWrapper

                    readonly property bool open: footerSearch.text.length > 0 || footerSearch.activeFocus
                    readonly property int realHeight: footerSearch.implicitHeight + footerSearch.anchors.topMargin + Tokens.padding.extraSmall

                    Layout.fillWidth: true
                    Layout.rightMargin: previewPanel.width
                    clip: true
                    implicitHeight: open ? realHeight : 0
                    opacity: open ? 1 : 0

                    FooterSearch {
                        id: footerSearch

                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top
                        anchors.topMargin: Tokens.padding.medium
                        results: splitContainer

                        transform: Matrix4x4 {
                            matrix: searchBg.deformMatrix
                        }
                    }

                    Behavior on implicitHeight {
                        Anim {}
                    }

                    Behavior on opacity {
                        Anim {
                            type: Anim.DefaultEffects
                        }
                    }
                }

                ColumnLayout {
                    id: footer

                    Layout.fillWidth: true
                    spacing: 0

                    // Saving: the name to save as, over the status bar.
                    StyledTextField {
                        id: nameField

                        visible: window.save
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: Tokens.padding.medium
                        Layout.preferredWidth: Math.max(Tokens.sizes.fileDialog.minSearchWidth, footer.width * 0.7)
                        radius: Tokens.rounding.small
                        verticalPadding: Tokens.padding.small
                        placeholderText: qsTr("Save as")
                        persistentSelection: true

                        Keys.onReturnPressed: window.accept()
                        Keys.onEnterPressed: window.accept()
                        Keys.onEscapePressed: Picker.cancel()
                    }

                    StatusBar {
                        id: statusBar

                        Layout.fillWidth: true
                        picker: true
                        activeModel: splitContainer.activeModel
                        activeTab: TabManager.currentTab
                        zoomLevel: window.zoomLevel
                        selectedCount: splitContainer.selectedPaths.length
                        selectedName: splitContainer.selectedPaths.length === 1 ? splitContainer.selectedPaths[0].split("/").pop() : ""
                        selectedEntry: window.selectedEntries.length === 1 ? window.selectedEntries[0] : null
                        message: window.replacing ? qsTr("\"%1\" is already here, and will be replaced").arg(nameField.text) : ""
                        onZoomChanged: level => window.zoomLevel = level

                        trailing: [
                            SplitButton {
                                id: filterButton

                                // The file types offered, as menu items.
                                property list<MenuItem> filterItems

                                visible: filterItems.length > 1
                                Layout.fillHeight: true
                                Layout.rightMargin: Tokens.spacing.small
                                type: SplitButton.Tonal
                                menuOnTop: true
                                menuItems: filterItems
                                active: filterItems[Picker.currentFilter] ?? null
                                stateLayer.onClicked: filterButton.expanded = !filterButton.expanded
                                menu.onItemSelected: item => Picker.currentFilter = filterItems.indexOf(item)

                                Component.onCompleted: {
                                    const items = [];
                                    for (const f of Picker.filters)
                                        items.push(filterItem.createObject(filterButton, { text: f.label }));
                                    filterItems = items;
                                }
                            },
                            TextButton {
                                id: confirmButton

                                Layout.fillHeight: true
                                Layout.preferredWidth: Math.max(confirmButton.implicitWidth, cancelButton.implicitWidth)
                                isRound: true
                                horizontalPadding: Tokens.padding.largeIncreased
                                disabled: window.choice.length === 0
                                text: window.confirmLabel
                                onClicked: window.accept()
                            },
                            TextButton {
                                id: cancelButton

                                Layout.fillHeight: true
                                Layout.preferredWidth: Math.max(confirmButton.implicitWidth, cancelButton.implicitWidth)
                                type: ButtonBase.Tonal
                                isRound: true
                                horizontalPadding: Tokens.padding.largeIncreased
                                text: qsTr("Cancel")
                                onClicked: Picker.cancel()
                            }
                        ]
                    }
                }
            }
        }

        Component {
            id: filterItem

            MenuItem {}
        }

        // Back and forward mouse buttons, as in the file manager.
        MouseArea {
            anchors.fill: parent
            z: -1
            acceptedButtons: Qt.BackButton | Qt.ForwardButton
            onClicked: mouse => {
                const tab = TabManager.currentTab;
                if (!tab)
                    return;
                if (mouse.button === Qt.BackButton && tab.canGoBack)
                    tab.goBack();
                else if (mouse.button === Qt.ForwardButton && tab.canGoForward)
                    tab.goForward();
            }
        }

        // Escape cancels once there's nothing else for it to close.
        Shortcut {
            sequence: "Escape"
            enabled: splitContainer.selectedPaths.length === 0 && !footerSearch.activeFocus && footerSearch.text.length === 0 && !navBar.isEditingPath && !navBar.isDeepSearching && !window.save
            onActivated: Picker.cancel()
        }

        // The file manager's shortcuts that make sense while choosing, as the
        // user has bound them.
        AppShortcut {
            actionId: "view.toggleHidden"
            onActivated: AppController.showHidden = !AppController.showHidden
        }

        AppShortcut {
            actionId: "edit.selectAll"
            active: Picker.multiple
            onActivated: splitContainer.selectAll()
        }

        AppShortcut {
            actionId: "edit.clearSelection"
            onActivated: splitContainer.clearSelection()
        }

        AppShortcut {
            actionId: "view.grid"
            onActivated: if (TabManager.currentTab) TabManager.currentTab.viewMode = 0
        }

        AppShortcut {
            actionId: "view.details"
            onActivated: if (TabManager.currentTab) TabManager.currentTab.viewMode = 1
        }

        AppShortcut {
            actionId: "view.compact"
            onActivated: if (TabManager.currentTab) TabManager.currentTab.viewMode = 2
        }

        AppShortcut {
            actionId: "nav.back"
            onActivated: if (TabManager.currentTab && TabManager.currentTab.canGoBack) TabManager.currentTab.goBack()
        }

        AppShortcut {
            actionId: "nav.forward"
            onActivated: if (TabManager.currentTab && TabManager.currentTab.canGoForward) TabManager.currentTab.goForward()
        }

        AppShortcut {
            actionId: "nav.parent"
            onActivated: if (TabManager.currentTab) TabManager.currentTab.goUp()
        }

        AppShortcut {
            actionId: "nav.home"
            onActivated: if (TabManager.currentTab) TabManager.currentTab.currentPath = FileUtils.home
        }

        AppShortcut {
            actionId: "nav.search"
            onActivated: footerSearch.open("")
        }

        AppShortcut {
            actionId: "nav.searchSubfolders"
            onActivated: navBar.openDeepSearch()
        }

        AppShortcut {
            actionId: "nav.address"
            onActivated: navBar.openAddressEdit()
        }

        AppShortcut {
            actionId: "view.refresh"
            onActivated: if (splitContainer.activeModel) splitContainer.activeModel.refresh()
        }

        AppShortcut {
            actionId: "view.previewPanel"
            onActivated: previewPanel.expanded = !previewPanel.expanded
        }

        AppShortcut {
            actionId: "view.zoomIn"
            onActivated: window.zoomLevel = Math.min(180, window.zoomLevel + 16)
        }

        AppShortcut {
            actionId: "view.zoomOut"
            onActivated: window.zoomLevel = Math.max(48, window.zoomLevel - 16)
        }

        AppShortcut {
            actionId: "view.zoomReset"
            onActivated: window.zoomLevel = 80
        }
    }
}
