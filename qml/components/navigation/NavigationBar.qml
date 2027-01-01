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
    property bool isSearching: false
    property bool isFiltering: false
    property string searchText: ""
    property string filterText: ""
    property var pathSuggestions: []
    property int selectedSuggestionIndex: -1
    property bool showSuggestions: false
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
    signal searchRequested(string query)
    signal filterRequested(string filter)
    signal preferencesRequested()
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

    // Navigating away ends an active search: the filter is bound to the old
    // directory, so leaving it set would show a stale "searching" state (and
    // make Backspace clear the filter instead of going up).
    onActiveTabChanged: {
        if (root.isSearching || root.searchText.length > 0)
            root.clearSearch();
    }

    Connections {
        target: root.activeTab
        function onCurrentPathChanged() {
            if (root.isSearching || root.searchText.length > 0)
                root.clearSearch();
        }
        function onSplitPathChanged() {
            if (root.isSearching || root.searchText.length > 0)
                root.clearSearch();
        }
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
        NavButton {
            icon: "arrow_upward"
        label.anchors.verticalCenterOffset: 0
            tip: qsTr("Up (Alt+Up)")
            disabled: !root.activeTab
            onClicked: root.activeTab.goUp()
        }
        // Path & Breadcrumbs Bar / Search Bar
        StyledRect {
            id: location

            Layout.fillWidth: true
            Layout.leftMargin: Tokens.spacing.small - navRow.spacing
            Layout.rightMargin: Tokens.spacing.small - navRow.spacing
            implicitHeight: pathComponents.implicitHeight + Tokens.padding.extraSmall * 2
            z: (root.isEditingPath && root.showSuggestions) ? 500 : 1

            radius: Tokens.rounding.full
            color: Colours.tPalette.m3surfaceContainerHigh
            border.color: (root.isEditingPath || root.isSearching) ? Colours.palette.m3primary : Qt.alpha(Colours.palette.m3primary, 0)
            border.width: (root.isEditingPath || root.isSearching) ? 1.5 : 0

            // Path segments, drawn as caelestia-shell's HeaderBar draws them:
            // a ButtonRow of round TextButtons, the current folder filled.
            ButtonRow {
                id: pathComponents

                anchors.fill: parent
                anchors.margins: Tokens.padding.extraSmall
                visible: !root.isEditingPath && !root.isSearching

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
                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.IBeamCursor
                        onClicked: root.openAddressEdit()
                    }
                }
            }
            // Editable Address Bar
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Tokens.padding.small
                anchors.rightMargin: Tokens.padding.small
                visible: root.isEditingPath && !root.isSearching
                spacing: Tokens.spacing.small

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

                // Clear Button
                Item {
                    implicitWidth: 22
                    implicitHeight: 22

                    MaterialIcon {
                        anchors.centerIn: parent
                        text: "backspace"
                        color: Colours.palette.m3onSurfaceVariant
                        fontStyle: Tokens.font.icon.small
                    }

                    MouseArea {
                        id: clearPathHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            pathInput.text = "";
                            root.updateSuggestions();
                        }
                    }

                    StyledToolTip {
                        text: qsTr("Clear")
                        visible: clearPathHover.containsMouse
                    }
                }

                // Dropdown Chevron
                Item {
                    implicitWidth: 22
                    implicitHeight: 22

                    MaterialIcon {
                        anchors.centerIn: parent
                        text: root.showSuggestions ? "expand_less" : "expand_more"
                        color: Colours.palette.m3onSurfaceVariant
                        fontStyle: Tokens.font.icon.small
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.showSuggestions = !root.showSuggestions;
                            if (root.showSuggestions) root.updateSuggestions();
                        }
                    }
                }

                // Accept Button
                Item {
                    implicitWidth: 22
                    implicitHeight: 22

                    MaterialIcon {
                        anchors.centerIn: parent
                        text: "check"
                        color: Colours.palette.m3onSurfaceVariant
                        fontStyle: Tokens.font.icon.small
                    }

                    MouseArea {
                        id: acceptPathHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            root.commitPath();
                        }
                    }

                    StyledToolTip {
                        text: qsTr("Go to location")
                        visible: acceptPathHover.containsMouse
                    }
                }
            }

            // Autocompletion Suggestions Dropdown Popup
            StyledRect {
                id: suggestionsPopup
                visible: root.isEditingPath && root.showSuggestions && root.pathSuggestions.length > 0 && !root.isSearching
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


            // Search Bar
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: Tokens.padding.medium
                anchors.rightMargin: Tokens.padding.small
                visible: root.isSearching
                spacing: Tokens.spacing.small

                MaterialIcon {
                    text: "search"
                    color: Colours.palette.m3primary
                    fontStyle: Tokens.font.icon.small
                }

                TextInput {
                    id: searchInput
                    Layout.fillWidth: true
                    color: Colours.palette.m3onSurface
                    font: Tokens.font.body.small
                    selectByMouse: true
                    cursorVisible: focus
                    text: root.searchText

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.IBeamCursor
                        acceptedButtons: Qt.NoButton
                    }

                    onTextChanged: {
                        root.searchText = text;
                        root.searchRequested(text);
                    }

                    // "/" opens search; never let it leak into the query.
                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Slash && event.modifiers === Qt.NoModifier) {
                            event.accepted = true;
                            return;
                        }
                        // Backspace on an empty query closes the filter instead
                        // of being swallowed by the empty text field.
                        if (event.key === Qt.Key_Backspace && searchInput.text.length === 0) {
                            root.closeSearch();
                            event.accepted = true;
                            return;
                        }
                    }

                    // Enter/arrows hand keyboard control to the results view so
                    // search matches can be picked without a mouse.
                    Keys.onReturnPressed: event => {
                        root.searchSelectFirst();
                        event.accepted = true;
                    }

                    Keys.onEnterPressed: event => {
                        root.searchSelectFirst();
                        event.accepted = true;
                    }

                    Keys.onDownPressed: event => {
                        root.searchStep(1);
                        event.accepted = true;
                    }

                    Keys.onUpPressed: event => {
                        root.searchStep(-1);
                        event.accepted = true;
                    }

                    Keys.onEscapePressed: event => {
                        // Close the search field and hand focus back to the
                        // results. The query is kept so the matches stay until
                        // explicitly cleared (search toggle or clear button).
                        root.isSearching = false;
                        root.focusResultsView();
                        event.accepted = true;
                    }
                }

                Item {
                    implicitWidth: 24
                    implicitHeight: 24

                    MaterialIcon {
                        anchors.centerIn: parent
                        text: "close"
                        color: Colours.palette.m3onSurfaceVariant
                        fontStyle: Tokens.font.icon.small
                    }

                    MouseArea {
                        id: closeSearchHover
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            searchInput.text = "";
                            root.searchText = "";
                            root.isSearching = false;
                            root.searchRequested("");
                            if (typeof splitContainer !== "undefined" && splitContainer) {
                                splitContainer.focusActiveView();
                            }
                        }
                    }

                    StyledToolTip {
                        text: qsTr("Close search (Esc)")
                        visible: closeSearchHover.containsMouse
                    }
                }
            }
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
        // An M3 connected button group: touching buttons with round outer
        // corners and small inner ones; the selected one becomes a pill.
        ButtonRow {
            spacing: 2

            ViewButton {
                icon: "grid_view"
                mode: 0
                first: true
                tip: qsTr("Icons view (Ctrl+1)")
            }

            ViewButton {
                icon: "view_list"
                mode: 1
                tip: qsTr("Details view (Ctrl+2)")
            }

            ViewButton {
                icon: "view_compact"
                mode: 2
                last: true
                tip: qsTr("Compact view (Ctrl+3)")
            }
        }

        NavButton {
            icon: "info"
            tip: qsTr("Preview panel (F1)")
            disabled: false
            onClicked: root.togglePreview()
        }
        NavButton {
            icon: "settings"
            tip: qsTr("Preferences (Ctrl+,)")
            disabled: false
            onClicked: root.preferencesRequested()
        }    }

    function openSearch(initialChar) {
        // The address editor and the search bar are mutually exclusive. If the
        // editor were left open it would reappear as soon as the search is
        // dismissed with Esc.
        isEditingPath = false;
        showSuggestions = false;
        isSearching = true;
        if (typeof initialChar === "string" && initialChar.length > 0) {
            searchText = initialChar;
            searchInput.text = initialChar;
            searchRequested(initialChar);
            searchInput.cursorPosition = searchInput.text.length;
        } else {
            searchInput.selectAll();
        }
        searchInput.forceActiveFocus();
    }

    // Drop the active search filter and go back to the plain directory listing.
    function clearSearch() {
        isSearching = false;
        searchText = "";
        if (typeof searchInput !== "undefined" && searchInput.text.length > 0)
            searchInput.text = "";
        searchRequested("");
    }

    // Used by the results view (Backspace): close the filter instead of
    // navigating to the parent directory, then keep focus on the results.
    function closeSearch() {
        clearSearch();
        focusResultsView();
    }

    function openAddressEdit() {
        // Opening the address editor cancels an active search so the editor is
        // actually visible and the listing is no longer filtered.
        if (isSearching || searchText.length > 0)
            clearSearch();
        isEditingPath = true;
        pathInput.forceActiveFocus();
        pathInput.selectAll();
    }

    function focusResultsView() {
        if (typeof splitContainer !== "undefined" && splitContainer) {
            splitContainer.focusActiveView();
        }
    }

    function searchSelectFirst() {
        if (typeof splitContainer !== "undefined" && splitContainer) {
            splitContainer.selectFirstResult();
        }
    }

    function searchStep(delta) {
        if (typeof splitContainer !== "undefined" && splitContainer) {
            splitContainer.stepSelection(delta);
        }
    }

    // caelestia-shell's HeaderBar NavButton: a round text icon button that
    // keeps the height of the location bar.
    component NavButton: IconButton {
        property string tip

        Layout.fillHeight: true
        Layout.topMargin: Tokens.padding.medium
        Layout.bottomMargin: Tokens.padding.medium
        implicitWidth: {
            const w = height - Tokens.padding.extraSmall * 2;
            return w + (w % 2);
        }

        type: IconButton.Text
        isRound: true

        StyledToolTip {
            text: parent.tip
            visible: parent.hovered && parent.tip.length > 0
        }
    }

    // The view modes as tonal toggles, like the HeaderBar's hidden-files one.
    component ViewButton: NavButton {
        id: viewButton

        required property int mode
        property bool first
        property bool last
        readonly property real full: height / 2
        property real innerRadius: internalChecked ? full : pressed ? Tokens.rounding.extraSmall : Tokens.rounding.small

        Behavior on innerRadius {
            Anim {
                type: Anim.FastSpatial
            }
        }

        isRound: false
        topLeftRadius: first ? full : innerRadius
        bottomLeftRadius: first ? full : innerRadius
        topRightRadius: last ? full : innerRadius
        bottomRightRadius: last ? full : innerRadius
        type: IconButton.Tonal
        internalChecked: root.activeTab !== null && root.activeTab.viewMode === mode
        onClicked: if (root.activeTab) root.activeTab.viewMode = mode
    }
}
