import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../"
import atlas

StyledRect {
    id: root

    required property var activeTab
    property int activePane: activeTab ? activeTab.activePane : 0
    property bool isEditingPath: false
    property bool isFiltering: false
    property string filterText: ""
    property var pathSuggestions: []
    property int selectedSuggestionIndex: -1
    property bool showSuggestions: false
    // The subfolder search, typed in the address bar. The footer field only
    // filters the open folder.
    property bool isDeepSearching: false
    // Shown as a check beside the menu's Preview Panel entry.
    property bool previewOpen: false
    property string deepQuery: ""
    // The location pill's height, for the tab track under it.
    readonly property real locationHeight: location.implicitHeight

    readonly property string ghostCompletionText: {
        if (!root.isEditingPath || !pathInput.text || pathInput.text.length === 0) return "";
        let cur = root.activeTab ? ((root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath) : "";
        let comp = FileUtils.getCompletedPath(pathInput.text, cur);
        if (comp.startsWith(pathInput.text) && comp.length > pathInput.text.length) {
            return comp.substring(pathInput.text.length);
        }
        if (root.pathSuggestions.length > 0) {
            let firstSugg = root.pathSuggestions[0].displayPath;
            if (firstSugg.startsWith(pathInput.text) && firstSugg.length > pathInput.text.length) {
                return firstSugg.substring(pathInput.text.length);
            }
        }
        return "";
    }

    readonly property var crumbs: {
        if (!root.activeTab) return [];
        let current = (root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath;
        if (!current) return [];
        let home = FileUtils.home;

        if (current.startsWith("recent:")) {
            return [{ name: qsTr("Recent"), path: current, icon: "history" }];
        } else if (current.indexOf("/.local/share/Trash") !== -1 || current.indexOf("trash:") !== -1) {
            return [{ name: qsTr("Trash"), path: current, icon: "delete" }];
        } else if (current === home) {
            return [{ name: qsTr("Home"), path: home, icon: "home" }];
        } else if (current.startsWith(home + "/")) {
            let rel = current.substring(home.length + 1);
            let parts = rel.split("/").filter(s => s.length > 0);
            let list = [{ name: qsTr("Home"), path: home, icon: "home" }];
            let accum = home;
            for (let part of parts) {
                accum += "/" + part;
                list.push({ name: part, path: accum, icon: "" });
            }
            return list;
        } else {
            let parts = current.split("/").filter(s => s.length > 0);
            let list = [{ name: qsTr("Root"), path: "/", icon: "hard_drive" }];
            let accum = "";
            for (let part of parts) {
                accum += "/" + part;
                list.push({ name: part, path: accum, icon: "" });
            }
            return list;
        }
    }

    function goToCrumb(index) {
        const crumb = crumbs[index];
        if (!crumb || !activeTab)
            return;
        if (activePane === 1 && activeTab.isSplit)
            activeTab.splitPath = crumb.path;
        else
            activeTab.currentPath = crumb.path;
    }

    function updateSuggestions() {
        if (!isEditingPath) {
            showSuggestions = false;
            return;
        }
        let cur = root.activeTab ? ((root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath) : "";
        pathSuggestions = FileUtils.getPathSuggestions(pathInput.text, cur);
        selectedSuggestionIndex = -1;
        showSuggestions = pathSuggestions.length > 0;
    }

    function applySuggestion(index) {
        if (index < 0 || index >= pathSuggestions.length) return;
        let item = pathSuggestions[index];
        pathInput.text = item.displayPath;
        pathInput.cursorPosition = pathInput.text.length;
        if (item.isDir) {
            updateSuggestions();
        } else {
            showSuggestions = false;
        }
    }

    function commitPath(customText) {
        let textToUse = (typeof customText === "string") ? customText : pathInput.text;
        if (selectedSuggestionIndex >= 0 && selectedSuggestionIndex < pathSuggestions.length && (!customText || customText.length === 0)) {
            textToUse = pathSuggestions[selectedSuggestionIndex].displayPath;
        }
        let trimmed = textToUse.trim();
        if (trimmed.startsWith("sftp://") || trimmed.startsWith("smb://") || trimmed.startsWith("ftp://") || trimmed.startsWith("ssh://")) {
            NetworkManager.connectUri(trimmed, "", true);
            showSuggestions = false;
            isEditingPath = false;
            return;
        }
        let proto = AppIntegration.handleCustomProtocol(trimmed);
        if (proto > 0) {
            root.specialProtocolInvoked(proto);
            showSuggestions = false;
            isEditingPath = false;
            return;
        }
        if (root.activeTab && trimmed.length > 0) {
            let cur = (root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath;
            let finalPath = FileUtils.expandPath(trimmed, cur);
            if (finalPath.length > 0) {
                if (root.activePane === 1 && root.activeTab.isSplit) {
                    root.activeTab.splitPath = finalPath;
                } else {
                    root.activeTab.currentPath = finalPath;
                }
            }
        }
        showSuggestions = false;
        isEditingPath = false;
    }

    signal togglePreview()
    signal toggleTerminal()
    signal createNewFolder()
    signal createNewFile()
    signal reload()
    signal filterRequested(string filter)
    signal preferencesRequested()
    signal managePlacesRequested()
    signal specialProtocolInvoked(int protocolId)

    implicitHeight: location.implicitHeight + Tokens.padding.medium * 2
    color: Colours.tPalette.m3surfaceContainer
    radius: Tokens.rounding.large
    z: (root.isEditingPath && root.showSuggestions) ? 500 : 10

    // Square off bottom corners so only top-left and top-right are rounded
    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.radius
        color: root.color
        z: -1
    }

    RowLayout {
        id: navRow

        anchors.fill: parent
        anchors.leftMargin: Tokens.padding.medium
        anchors.rightMargin: Tokens.padding.medium
        spacing: Tokens.spacing.extraSmall
        z: 10

        NavButton {
            icon: "arrow_back"
            tip: qsTr("Back (Alt+Left)")
            disabled: !root.activeTab || !root.activeTab.canGoBack
            onClicked: root.activeTab.goBack()
        }
        NavButton {
            icon: "arrow_forward"
            tip: qsTr("Forward (Alt+Right)")
            disabled: !root.activeTab || !root.activeTab.canGoForward
            onClicked: root.activeTab.goForward()
        }
        // Path & Breadcrumbs Bar / Search Bar
        StyledRect {
            id: location

            Layout.fillWidth: true
            Layout.leftMargin: Tokens.spacing.small - navRow.spacing
            Layout.rightMargin: Tokens.spacing.small - navRow.spacing
            implicitHeight: crumbClip.implicitHeight + Tokens.padding.extraSmall * 2
            z: (root.isEditingPath && root.showSuggestions) ? 500 : 1

            radius: Tokens.rounding.full
            color: Colours.tPalette.m3surfaceContainerHigh
            border.color: root.isEditingPath || root.isDeepSearching ? Colours.palette.m3primary : Qt.alpha(Colours.palette.m3primary, 0)
            border.width: root.isEditingPath || root.isDeepSearching ? 1.5 : 0

            Behavior on border.color {
                CAnim {}
            }

            // Path segments, drawn as caelestia-shell's HeaderBar draws them:
            // a ButtonRow of round TextButtons, the current folder filled.
            //
            // A path too long for the bar slides left inside this clip, so the
            // current folder and the edit button stay in view.
            Item {
                id: crumbClip

                anchors.fill: parent
                anchors.margins: Tokens.padding.extraSmall
                anchors.rightMargin: Tokens.padding.extraSmall + barButtons.width + Tokens.spacing.extraSmall
                implicitHeight: pathComponents.implicitHeight
                clip: pathComponents.width > width

            ButtonRow {
                id: pathComponents

                anchors.top: parent.top
                anchors.bottom: parent.bottom
                x: parent.width - width
                width: Math.max(parent.width, implicitWidth)
                // Hidden by opacity, not visibility: an invisible ButtonRow
                // measures no height and the pill would collapse.
                opacity: root.isEditingPath || root.isDeepSearching ? 0 : 1
                enabled: !root.isEditingPath && !root.isDeepSearching

                Behavior on opacity {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }

                spacing: Tokens.spacing.extraSmall

                AnimatedRepeater {
                    id: repeater

                    model: root.crumbs.length

                    removeDuration: Tokens.anim.durations.expressiveSlowEffects

                    TextButton {
                        id: folder

                        required property int index
                        readonly property bool ignoreLayout: AnimatedRepeater.removing // For ButtonRow

                        Component.onCompleted: {
                            text = root.crumbs[index] ? root.crumbs[index].name : "";
                            label.animate = true;
                        }

                        isRound: true
                        shapeMorph: true
                        font: Tokens.font.label.medium
                        horizontalPadding: Tokens.padding.large
                        disabled: index === repeater.count - 1
                        onClicked: root.goToCrumb(index)

                        topLeftRadius: index === 0 ? Tokens.rounding.full : undefined
                        bottomLeftRadius: index === 0 ? Tokens.rounding.full : undefined

                        inactiveColour: Qt.alpha(Colours.palette.m3primaryContainer, 0)
                        inactiveOnColour: Colours.palette.m3onSurfaceVariant
                        disabledColour: Colours.palette.m3primaryContainer
                        disabledOnColour: Colours.palette.m3onPrimaryContainer

                        opacity: AnimatedRepeater.adding || AnimatedRepeater.removing ? 0 : 1

                        Behavior on opacity {
                            Anim {
                                type: Anim.SlowEffects
                            }
                        }

                        Behavior on implicitWidth {
                            enabled: !folder.AnimatedRepeater.adding

                            Anim {}
                        }

                        Connections {
                            function onCrumbsChanged(): void {
                                const crumb = root.crumbs[folder.index];
                                if (crumb !== undefined)
                                    folder.text = crumb.name;
                            }

                            target: root
                        }
                    }
                }

                // The free space after the path opens the address editor.
                // ButtonRow reads fillWidth, not Layout.fillWidth; without it
                // this area had no width and the path couldn't be edited.
                Item {
                    id: addressEditArea

                    property bool fillWidth: true

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.IBeamCursor
                        onClicked: root.openAddressEdit()
                    }

                    // Says the space can be typed in; hidden when the path
                    // leaves too little room for it.
                    RowLayout {
                        id: addressHint

                        readonly property string keys: (ShortcutManager.bindings["nav.address"] || [])[0] || ""

                        anchors.right: parent.right
                        anchors.rightMargin: Tokens.padding.small
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: Tokens.spacing.small
                        visible: parent.width >= implicitWidth + Tokens.padding.large * 2

                        StyledText {
                            text: qsTr("Type a path")
                            color: Colours.palette.m3outline
                            font: Tokens.font.label.medium
                        }

                        StyledRect {
                            visible: addressHint.keys.length > 0
                            implicitWidth: keyLabel.implicitWidth + Tokens.padding.small * 2
                            implicitHeight: keyLabel.implicitHeight + Tokens.padding.extraSmall
                            radius: Tokens.rounding.small
                            color: Colours.tPalette.m3surfaceContainerHighest

                            StyledText {
                                id: keyLabel

                                anchors.centerIn: parent
                                text: addressHint.keys
                                color: Colours.palette.m3onSurfaceVariant
                                font: Tokens.font.label.small
                            }
                        }
                    }
                }
            }
            }

            // Edit the path (B). While editing, the edit button confirms.
            Row {
                id: barButtons

                anchors.right: parent.right
                anchors.rightMargin: Tokens.padding.extraSmall
                anchors.verticalCenter: parent.verticalCenter
                spacing: Tokens.spacing.extraSmall

                IconButton {
                    id: editButton

                    visible: !root.isDeepSearching
                    implicitHeight: {
                        const h = location.height - Tokens.padding.extraSmall * 2;
                        return h - (h % 2);
                    }

                    type: root.isEditingPath ? IconButton.Filled : IconButton.Text
                    isRound: true
                    icon: root.isEditingPath ? "check" : "edit"
                    font: Tokens.font.icon.small
                    onClicked: root.isEditingPath ? root.commitPath() : root.openAddressEdit()

                    StyledToolTip {
                        text: root.isEditingPath ? qsTr("Go to location (Enter)") : qsTr("Edit path (%1)").arg(addressHint.keys)
                        visible: editButton.hovered
                    }
                }
            }

            // Subfolder search field
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Tokens.padding.medium
                anchors.rightMargin: Tokens.padding.extraSmall + barButtons.width + Tokens.spacing.small
                // Fades and slides in over the breadcrumbs.
                opacity: root.isDeepSearching ? 1 : 0
                visible: opacity > 0
                transform: Translate {
                    x: root.isDeepSearching ? 0 : Tokens.padding.large

                    Behavior on x {
                        Anim {
                            type: Anim.DefaultSpatial
                        }
                    }
                }
                spacing: Tokens.spacing.small

                Behavior on opacity {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }

                MaterialIcon {
                    text: "search"
                    color: Colours.palette.m3primary
                    fontStyle: Tokens.font.icon.small
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    TextInput {
                        id: deepInput

                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        color: Colours.palette.m3onSurface
                        selectionColor: Colours.palette.m3primaryContainer
                        selectedTextColor: Colours.palette.m3onPrimaryContainer
                        font: Tokens.font.body.small
                        selectByMouse: true
                        cursorVisible: activeFocus
                        clip: true

                        // Each change restarts the search, so wait for a pause.
                        onTextChanged: deepDelay.restart()

                        Keys.onReturnPressed: root.deepSelectFirst()
                        Keys.onEnterPressed: root.deepSelectFirst()
                        Keys.onDownPressed: if (typeof splitContainer !== "undefined" && splitContainer) splitContainer.stepSelection(1)
                        Keys.onUpPressed: if (typeof splitContainer !== "undefined" && splitContainer) splitContainer.stepSelection(-1)
                        Keys.onEscapePressed: root.closeDeepSearch()

                        Timer {
                            id: deepDelay

                            interval: 250
                            onTriggered: root.deepQuery = deepInput.text.trim()
                        }
                    }

                    StyledText {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        visible: deepInput.text.length === 0
                        text: qsTr("Search %1 and its subfolders").arg(root.crumbs.length > 0 ? root.crumbs[root.crumbs.length - 1].name : qsTr("this folder"))
                        color: Colours.palette.m3outline
                        font: deepInput.font
                        elide: Text.ElideRight
                    }
                }
            }

            // Editable Address Bar
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Tokens.padding.medium
                anchors.rightMargin: Tokens.padding.extraSmall + barButtons.width + Tokens.spacing.small
                // Fades and slides in over the breadcrumbs.
                opacity: root.isEditingPath ? 1 : 0
                visible: opacity > 0
                transform: Translate {
                    x: root.isEditingPath ? 0 : Tokens.padding.large

                    Behavior on x {
                        Anim {
                            type: Anim.DefaultSpatial
                        }
                    }
                }
                spacing: Tokens.spacing.small

                Behavior on opacity {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }

                MaterialIcon {
                    text: "folder"
                    color: Colours.palette.m3onSurfaceVariant
                    fontStyle: Tokens.font.icon.small
                }

                Item {
                    id: inputContainer
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    TextInput {
                        id: pathInput
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.activeTab ? ((root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath) : ""
                        color: Colours.palette.m3onSurface
                        selectionColor: Colours.palette.m3primaryContainer
                        selectedTextColor: Colours.palette.m3onPrimaryContainer
                        font: Tokens.font.body.small
                        selectByMouse: true
                        cursorVisible: focus
                        z: 2

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.IBeamCursor
                            acceptedButtons: Qt.NoButton
                        }

                        onTextChanged: {
                            if (root.isEditingPath && activeFocus) {
                                root.updateSuggestions();
                            }
                        }

                        onActiveFocusChanged: {
                            if (activeFocus && root.isEditingPath) {
                                root.updateSuggestions();
                            }
                        }

                        Keys.onTabPressed: event => {
                            if (root.ghostCompletionText.length > 0) {
                                pathInput.text = pathInput.text + root.ghostCompletionText;
                                pathInput.cursorPosition = pathInput.text.length;
                                root.updateSuggestions();
                                event.accepted = true;
                                return;
                            }
                            let cur = root.activeTab ? ((root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath) : "";
                            let comp = FileUtils.getCompletedPath(pathInput.text, cur);
                            if (comp !== pathInput.text) {
                                pathInput.text = comp;
                                pathInput.cursorPosition = pathInput.text.length;
                                root.updateSuggestions();
                            } else if (root.pathSuggestions.length > 0) {
                                root.showSuggestions = true;
                                root.selectedSuggestionIndex = (root.selectedSuggestionIndex + 1) % root.pathSuggestions.length;
                                pathInput.text = root.pathSuggestions[root.selectedSuggestionIndex].displayPath;
                                pathInput.cursorPosition = pathInput.text.length;
                            }
                            event.accepted = true;
                        }

                        Keys.onRightPressed: event => {
                            if (pathInput.cursorPosition === pathInput.text.length && root.ghostCompletionText.length > 0) {
                                pathInput.text = pathInput.text + root.ghostCompletionText;
                                pathInput.cursorPosition = pathInput.text.length;
                                root.updateSuggestions();
                                event.accepted = true;
                                return;
                            }
                            event.accepted = false;
                        }

                        Keys.onDownPressed: event => {
                            if (root.pathSuggestions.length > 0) {
                                root.showSuggestions = true;
                                root.selectedSuggestionIndex = (root.selectedSuggestionIndex + 1) % root.pathSuggestions.length;
                                event.accepted = true;
                            }
                        }

                        Keys.onUpPressed: event => {
                            if (root.pathSuggestions.length > 0) {
                                root.showSuggestions = true;
                                root.selectedSuggestionIndex = (root.selectedSuggestionIndex - 1 + root.pathSuggestions.length) % root.pathSuggestions.length;
                                event.accepted = true;
                            }
                        }

                        Keys.onEscapePressed: event => {
                            if (root.showSuggestions) {
                                root.showSuggestions = false;
                                event.accepted = true;
                            } else {
                                root.isEditingPath = false;
                            }
                        }

                        onAccepted: {
                            root.commitPath();
                        }
                    }

                    StyledText {
                        id: ghostLabel
                        anchors.left: parent.left
                        anchors.leftMargin: pathInput.contentWidth
                        anchors.verticalCenter: parent.verticalCenter
                        text: root.ghostCompletionText
                        font: pathInput.font
                        color: Colours.palette.m3onSurfaceVariant
                        opacity: 0.45
                        visible: root.ghostCompletionText.length > 0 && pathInput.activeFocus && pathInput.cursorPosition === pathInput.text.length
                        z: 1
                    }
                }

                IconButton {
                    id: cancelEditButton

                    type: IconButton.Text
                    isRound: true
                    icon: "close"
                    font: Tokens.font.icon.small
                    onClicked: root.cancelAddressEdit()

                    StyledToolTip {
                        text: qsTr("Cancel (Esc)")
                        visible: cancelEditButton.hovered
                    }
                }
            }

            // Autocompletion Suggestions Dropdown Popup
            StyledRect {
                id: suggestionsPopup
                visible: root.isEditingPath && root.showSuggestions && root.pathSuggestions.length > 0
                z: 300
                y: parent.height + 4
                anchors.left: parent.left
                width: Math.max(parent.width, 360)
                implicitHeight: Math.min(suggestionsList.contentHeight + Tokens.padding.extraSmall * 2, 240)
                radius: Tokens.rounding.large
                color: Colours.palette.m3surfaceContainerLow
                border.color: Colours.palette.m3outlineVariant
                border.width: 1

                ListView {
                    id: suggestionsList
                    anchors.fill: parent
                    anchors.margins: Tokens.padding.extraSmall
                    clip: true
                    model: root.pathSuggestions
                    spacing: 2

                    ScrollBar.vertical: StyledScrollBar {
                        flickable: suggestionsList
                    }

                    delegate: StyledRect {
                        id: suggItem
                        required property int index
                        required property var modelData

                        width: suggestionsList.width
                        implicitHeight: 32
                        radius: Tokens.rounding.small
                        color: (root.selectedSuggestionIndex === index || suggHover.containsMouse) ? Colours.tPalette.m3surfaceContainerHigh : Qt.alpha(Colours.tPalette.m3surfaceContainerHigh, 0)

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: Tokens.padding.small
                            anchors.rightMargin: Tokens.padding.small
                            spacing: Tokens.spacing.small

                            MaterialIcon {
                                text: suggItem.modelData.icon || (suggItem.modelData.isDir ? "folder" : "description")
                                color: suggItem.modelData.isDir ? Colours.palette.m3primary : Colours.palette.m3onSurfaceVariant
                                fontStyle: Tokens.font.icon.small
                            }

                            StyledText {
                                Layout.fillWidth: true
                                text: suggItem.modelData.displayPath
                                font: Tokens.font.body.small
                                color: Colours.palette.m3onSurface
                                elide: Text.ElideMiddle
                            }

                            StyledText {
                                visible: suggItem.modelData.isDir
                                text: qsTr("Folder")
                                font: Tokens.font.label.small
                                color: Colours.palette.m3outline
                            }
                        }

                        MouseArea {
                            id: suggHover
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.applySuggestion(suggItem.index);
                                pathInput.forceActiveFocus();
                            }
                            onDoubleClicked: {
                                root.commitPath(suggItem.modelData.displayPath);
                            }
                        }
                    }
                }
            }


        }

        // Search subfolders: turns the address bar into a search field.
        NavButton {
            id: searchButton

            type: IconButton.Tonal
            isToggle: true
            checked: root.isDeepSearching
            icon: "search"
            tip: root.isDeepSearching ? qsTr("Close search (Esc)") : qsTr("Search subfolders (%1)").arg((ShortcutManager.bindings["nav.searchSubfolders"] || [])[0] || "")
            onClicked: root.isDeepSearching ? root.closeDeepSearch() : root.openDeepSearch()
        }

        IconTextButton {
            visible: {
                if (!root.activeTab) return false;
                let p = (root.activePane === 1 && root.activeTab.isSplit) ? root.activeTab.splitPath : root.activeTab.currentPath;
                return p && (p.indexOf("/Trash") !== -1 || p.indexOf("trash:") !== -1);
            }
            type: TextButton.Text
            isRound: true
            icon: "delete"
            text: qsTr("Empty Trash")
            font: Tokens.font.label.medium
            inactiveOnColour: hovered ? Colours.palette.m3error : Colours.palette.m3onSurfaceVariant
            onClicked: FileOperations.emptyTrash()

            StyledToolTip {
                text: qsTr("Empty all items in Trash")
                visible: parent.hovered
            }
        }
        // View mode as caelestia's split button: the left half steps to the
        // next mode, the arrow lists them all.
        SplitButton {
            id: viewModeButton

            readonly property int mode: root.activeTab ? root.activeTab.viewMode : 0

            Layout.alignment: Qt.AlignVCenter
            type: SplitButton.Tonal
            horizontalPadding: Tokens.padding.small
            verticalPadding: Tokens.padding.extraSmall
            disabled: !root.activeTab

            active: menuItems[Math.max(0, Math.min(menuItems.length - 1, mode))]
            stateLayer.onClicked: if (root.activeTab) root.activeTab.viewMode = (mode + 1) % menuItems.length
            menu.onItemSelected: item => { if (root.activeTab) root.activeTab.viewMode = item.value; }

            menuItems: [
                MenuItem {
                    icon: "grid_view"
                    text: qsTr("Icons")
                    activeText: ""
                    value: 0
                },
                MenuItem {
                    icon: "view_list"
                    text: qsTr("Details")
                    activeText: ""
                    value: 1
                },
                MenuItem {
                    icon: "view_compact"
                    text: qsTr("Compact")
                    activeText: ""
                    value: 2
                }
            ]

            StyledToolTip {
                text: qsTr("View mode (Ctrl+1, Ctrl+2, Ctrl+3)")
                visible: viewModeButton.stateLayer.containsMouse && !viewModeButton.expanded
            }
        }

        // Dolphin-style app menu: the less used window controls in one place.
        NavButton {
            id: appMenuButton

            icon: "menu"
            tip: appMenu.expanded ? "" : qsTr("Menu")
            disabled: false
            onClicked: appMenu.expanded = !appMenu.expanded
        }
    }

    Menu {
        id: appMenu

        attachTo: appMenuButton
        marginY: Tokens.spacing.small
        active: null
        onItemSelected: item => {
            if (item.value === "preview")
                root.togglePreview();
            else if (item.value === "places")
                root.managePlacesRequested();
            else if (item.value === "preferences")
                root.preferencesRequested();
        }

        items: [
            MenuItem {
                icon: "info"
                text: qsTr("Preview Panel")
                trailingIcon: root.previewOpen ? "check" : ""
                value: "preview"
            },
            MenuItem {
                icon: "tune"
                text: qsTr("Manage Places & Devices…")
                value: "places"
            },
            MenuItem {
                icon: "settings"
                text: qsTr("Preferences…")
                value: "preferences"
            }
        ]
    }
    function openDeepSearch() {
        isEditingPath = false;
        showSuggestions = false;
        isDeepSearching = true;
        deepInput.forceActiveFocus();
        deepInput.selectAll();
    }

    function closeDeepSearch() {
        deepDelay.stop();
        deepInput.text = "";
        deepQuery = "";
        isDeepSearching = false;
        focusResultsView();
    }

    function deepSelectFirst() {
        deepDelay.stop();
        deepQuery = deepInput.text.trim();
        if (typeof splitContainer !== "undefined" && splitContainer)
            splitContainer.selectFirstResult();
    }

    // The search belongs to the folder it was started in.
    Connections {
        target: root.activeTab
        function onCurrentPathChanged() {
            if (root.isDeepSearching)
                root.closeDeepSearch();
        }
        function onSplitPathChanged() {
            if (root.isDeepSearching)
                root.closeDeepSearch();
        }
    }

    Connections {
        target: TabManager
        function onCurrentIndexChanged() {
            if (root.isDeepSearching)
                root.closeDeepSearch();
        }
    }

    // Whether a window-space point lands on the address bar, its suggestions
    // or the search button, where clicks shouldn't dismiss them.
    function ownsPoint(gx: real, gy: real): bool {
        for (const item of [location, suggestionsPopup, searchButton]) {
            if (!item || !item.visible)
                continue;
            const p = item.mapFromItem(null, gx, gy);
            if (p.x >= 0 && p.y >= 0 && p.x < item.width && p.y < item.height)
                return true;
        }
        return false;
    }

    function cancelAddressEdit() {
        showSuggestions = false;
        isEditingPath = false;
        focusResultsView();
    }

    function openAddressEdit() {
        if (isDeepSearching)
            closeDeepSearch();
        isEditingPath = true;
        pathInput.forceActiveFocus();
        pathInput.selectAll();
    }

    function focusResultsView() {
        if (typeof splitContainer !== "undefined" && splitContainer) {
            splitContainer.focusActiveView();
        }
    }
    // caelestia-shell's HeaderBar NavButton: a round text icon button that
    // keeps the height of the location bar.
    component NavButton: IconButton {
        property string tip

        Layout.fillHeight: true
        Layout.topMargin: Tokens.padding.medium
        Layout.bottomMargin: Tokens.padding.medium
        // As wide as it is tall, so a filled or tonal one is a circle.
        implicitWidth: height

        type: IconButton.Text
        isRound: true

        StyledToolTip {
            text: parent.tip
            visible: parent.hovered && parent.tip.length > 0
        }
    }

}
