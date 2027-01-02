pragma ComponentBehavior: Bound

// atlas --pick: caelestia-shell's file dialog, as Atlas's own window.
// Adapted from caelestia-shell (30089ef7, components/filedialog/FileDialog.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtCore
import QtQuick
import QtQuick.Controls as Controls

Controls.ApplicationWindow {
    id: root

    property PickerState dState: PickerState {
        cwd: splitPath(TabManager.currentTab ? TabManager.currentTab.currentPath : FileUtils.expandPath("~"))
        showHidden: AppController.showHidden
        viewMode: pickerSettings.viewMode
        zoom: AppController.iconZoomLevel > 0 ? AppController.iconZoomLevel : 80
        onViewModeChanged: pickerSettings.viewMode = viewMode
        onZoomChanged: AppController.iconZoomLevel = Math.round(zoom)
    }

    // The picker's own view mode, kept between picks; the zoom is the file
    // manager's.
    Settings {
        id: pickerSettings

        category: "picker"
        property int viewMode: AppController.defaultViewMode
    }

    function handleEnter(): void {
        if (dState.save) {
            dState.accept();
            return;
        }

        if (dState.selectedPath?.isDir && !dState.folderMode && dState.deepSearching)
            dState.cdToPath(dState.selectedPath.path);
        else if (dState.selectedPath?.isDir && !dState.folderMode)
            dState.cdInto(dState.selectedPath.name);
        else
            dState.accept();
    }

    title: {
        if (Picker.title.length > 0)
            return Picker.title;
        if (dState.save)
            return qsTr("Save a file");
        return dState.folderMode ? qsTr("Select a folder") : qsTr("Select a file");
    }

    visible: true
    width: Math.min(1500, Screen.desktopAvailableWidth * 0.9)
    height: Math.min(800, Screen.desktopAvailableHeight * 0.9)
    minimumWidth: Math.min(850, Screen.desktopAvailableWidth)
    minimumHeight: Math.min(480, Screen.desktopAvailableHeight)

    color: Colours.tPalette.m3surface

    // Closing the window is cancelling.
    onClosing: Picker.cancel()

    Component.onCompleted: {
        if (dState.save) {
            if (Picker.suggestedName)
                search.selectName(Picker.suggestedName);
            search.forceActiveFocus();
        } else {
            keys.forceActiveFocus();
        }
    }

    Item {
        id: keys

        anchors.fill: parent
        focus: true

        Keys.onEscapePressed: {
            if (root.dState.selectedPath)
                root.dState.select(null, false);
            else
                Picker.cancel();
        }
        Keys.onReturnPressed: root.handleEnter()
        Keys.onEnterPressed: root.handleEnter()
        Keys.onPressed: event => {
            if (event.modifiers & Qt.ControlModifier) {
                if (event.key === Qt.Key_H)
                    root.dState.showHidden = !root.dState.showHidden;
                return;
            }

            if (/^[^\x00-\x1F\x7F-\x9F]+$/.test(event.text)) {
                search.text += event.text;
                search.forceActiveFocus();
            }
        }

        Keys.onLeftPressed: folderContents.navLeft()
        Keys.onRightPressed: folderContents.navRight()
        Keys.onUpPressed: folderContents.navUp()
        Keys.onDownPressed: folderContents.navDown()
    }

    // The file manager's shortcuts for these, as the user has bound them.
    AppShortcut {
        actionId: "view.zoomIn"
        onActivated: root.dState.zoomIn()
    }

    AppShortcut {
        actionId: "view.zoomOut"
        onActivated: root.dState.zoomOut()
    }

    AppShortcut {
        actionId: "view.zoomReset"
        onActivated: root.dState.zoom = 80
    }

    AppShortcut {
        actionId: "view.grid"
        onActivated: root.dState.viewMode = 0
    }

    AppShortcut {
        actionId: "view.details"
        onActivated: root.dState.viewMode = 1
    }

    AppShortcut {
        actionId: "view.compact"
        onActivated: root.dState.viewMode = 2
    }

    AppShortcut {
        actionId: "nav.searchSubfolders"
        active: !root.dState.save
        onActivated: {
            root.dState.searchSubfolders = !root.dState.searchSubfolders;
            if (root.dState.searchSubfolders)
                search.forceActiveFocus();
        }
    }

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
            borderRight: Tokens.padding.small
            borderTop: header.height
            borderBottom: buttons.height
        }

        BlobRect {
            id: searchBg

            x: searchWrapper.x + search.x - Tokens.padding.large
            anchors.bottom: parent.bottom
            anchors.bottomMargin: buttons.height - (searchWrapper.open ? 0 : searchWrapper.realHeight + 5)

            implicitWidth: search.width + Tokens.padding.large * 2
            implicitHeight: searchWrapper.realHeight
            group: blobGroup
            radius: Tokens.rounding.largeIncreased
            deformScale: 0.00003

            Behavior on anchors.bottomMargin {
                Anim {}
            }
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: keys.forceActiveFocus()
    }

    PickerSidebar {
        id: sidebar

        anchors.top: parent.top
        anchors.bottom: parent.bottom
        dState: root.dState
    }

    PickerHeader {
        id: header

        anchors.left: sidebar.right
        anchors.right: parent.right
        dState: root.dState
    }

    PickerContents {
        id: folderContents

        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: searchWrapper.top
        dState: root.dState
    }

    Item {
        id: searchWrapper

        readonly property bool open: root.dState.save || root.dState.search || root.dState.searchSubfolders
        readonly property int realHeight: search.implicitHeight + search.anchors.topMargin + Tokens.padding.extraSmall

        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.bottom: buttons.top

        clip: true
        implicitHeight: open ? realHeight : 0
        opacity: open ? 1 : 0

        PickerSearch {
            id: search

            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: Tokens.padding.medium
            dState: root.dState

            transform: Matrix4x4 {
                matrix: searchBg.deformMatrix
            }

            Keys.onReturnPressed: root.handleEnter()
            Keys.onEnterPressed: root.handleEnter()

            Keys.onEscapePressed: {
                if (text || !root.dState.save)
                    clear();
                else
                    Picker.cancel();
            }
            onActiveFocusChanged: {
                // A subfolder search stays up while you pick from its results.
                if (!activeFocus && text && !root.dState.save && !root.dState.searchSubfolders)
                    clear();
            }
            onTextChanged: {
                if (!text && !root.dState.save)
                    keys.forceActiveFocus();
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

    PickerButtons {
        id: buttons

        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        dState: root.dState
    }

    Behavior on color {
        CAnim {}
    }
}
