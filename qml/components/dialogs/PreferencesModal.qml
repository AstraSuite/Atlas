import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import "../"
import "../containers"
import "../controls"
import "../settings"
import atlas

MouseArea {
    id: root

    property bool expanded: false
    property int currentCategory: 0
    readonly property int placesPage: 5

    signal editPlaceRequested(int index, string name, string path, string iconName, bool isCustom)

    function openPage(page: int): void {
        currentCategory = page;
        expanded = true;
    }

    readonly property list<MenuItem> startupItems: [
        MenuItem {
            text: qsTr("Home Directory")
        },
        MenuItem {
            text: qsTr("Previous Session")
        },
        MenuItem {
            text: qsTr("Custom Path")
        }
    ]
    readonly property var startupValues: ["home", "last", "custom"]

    function startupIndex() {
        const v = AppController.defaultStartupDirectory;
        if (v === "home")
            return 0;
        if (v === "last")
            return 1;
        return 2;
    }

    readonly property list<MenuItem> thumbSizeItems: [
        MenuItem {
            text: qsTr("10 MB")
        },
        MenuItem {
            text: qsTr("100 MB")
        },
        MenuItem {
            text: qsTr("1 GB")
        },
        MenuItem {
            text: qsTr("No limit")
        }
    ]
    readonly property var thumbSizeValues: [10, 100, 1024, 0]

    readonly property list<MenuItem> viewModeItems: [
        MenuItem {
            text: qsTr("Grid View")
        },
        MenuItem {
            text: qsTr("Details View")
        },
        MenuItem {
            text: qsTr("Compact View")
        }
    ]
    readonly property var viewModeValues: [0, 1, 2]

    readonly property list<MenuItem> folderCountItems: [
        MenuItem {
            text: qsTr("Never")
        },
        MenuItem {
            text: qsTr("Local files only")
        },
        MenuItem {
            text: qsTr("Always")
        }
    ]
    readonly property var folderCountValues: [0, 1, 2]

    readonly property list<MenuItem> dateFormatItems: [
        MenuItem {
            text: qsTr("ISO (YYYY-MM-DD)")
        },
        MenuItem {
            text: qsTr("Short (MM/DD/YY)")
        },
        MenuItem {
            text: qsTr("Long (Date Time)")
        },
        MenuItem {
            text: qsTr("Custom")
        }
    ]
    // Index = Colours.style: follow KiiteShell, Material 3, TTY
    readonly property list<MenuItem> styleItems: [
        MenuItem {
            text: qsTr("Follow KiiteShell")
        },
        MenuItem {
            text: qsTr("Material 3")
        },
        MenuItem {
            text: qsTr("TTY")
        }
    ]

    // Order matches dateFormatItems: ISO, Short, Long
    readonly property var dateFormatValues: [1, 0, 2, 3]

    readonly property list<MenuItem> iconSizeItems: [
        MenuItem {
            text: qsTr("Small (16px)")
        },
        MenuItem {
            text: qsTr("Medium (20px)")
        },
        MenuItem {
            text: qsTr("Large (24px)")
        },
        MenuItem {
            text: qsTr("X-Large (32px)")
        }
    ]
    readonly property var iconSizeValues: [16, 20, 24, 32]

    readonly property list<MenuItem> sortOrderItems: [
        MenuItem {
            text: qsTr("Ascending")
            icon: "arrow_upward"
        },
        MenuItem {
            text: qsTr("Descending")
            icon: "arrow_downward"
        }
    ]

    readonly property list<MenuItem> sortFieldItems: [
        MenuItem {
            text: qsTr("Name")
        },
        MenuItem {
            text: qsTr("Size")
        },
        MenuItem {
            text: qsTr("Date")
        },
        MenuItem {
            text: qsTr("Type")
        }
    ]
    readonly property var sortFieldValues: [0, 1, 2, 3]

    // Order matches FileOperations::TransferEngine.
    readonly property list<MenuItem> transferEngineItems: [
        MenuItem {
            text: qsTr("Standard")
        },
        MenuItem {
            text: qsTr("Rsync")
        },
        MenuItem {
            text: qsTr("Custom Command")
        }
    ]

    anchors.fill: parent
    visible: opacity > 0.001
    enabled: expanded
    hoverEnabled: expanded
    cursorShape: expanded ? Qt.ArrowCursor : undefined
    z: 110

    opacity: expanded ? 1.0 : 0.0
    Behavior on opacity { Anim { type: Anim.FastEffects } }

    onClicked: root.expanded = false
    onWheel: wheel => wheel.accepted = true
    Keys.onEscapePressed: {
        root.expanded = false;
        if (content.item)
            content.item.abortRecorder();
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.alpha(Colours.palette.m3scrim, 0.45)
    }

    // Built after startup; see LazyContent.
    LazyContent {
        id: content
        expanded: root.expanded
        sourceComponent: Item {
            function abortRecorder() {
                shortcutsTab.abortRecorder();
            }

            StyledRect {
                id: modalCard

                anchors.centerIn: parent
                width: Math.min(parent.width - 64, 980)
                height: Math.min(parent.height - 64, 720)
                implicitWidth: 980
                implicitHeight: 720

                radius: Tokens.rounding.large
                ttyFrame: true
                color: Colours.palette.m3surfaceContainerHigh

                scale: root.expanded ? 1.0 : 0.94
                Behavior on scale {
                    Anim {
                        type: Anim.FastEffects
                        easing: Tokens.anim.standard
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    onClicked: mouse => mouse.accepted = true
                    onWheel: wheel => wheel.accepted = true
                }

                ColumnLayout {
                    anchors.fill: parent
                    // A thin frame around the pages: their rows carry
                    // little padding, so a wide one looked heavy.
                    anchors.margins: Tokens.padding.small
                    anchors.leftMargin: Tokens.padding.medium
                    spacing: Tokens.spacing.small

                    // Header
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Tokens.spacing.small

                        MaterialIcon {
                            text: "settings"
                            color: Colours.palette.m3primary
                            fontStyle: Tokens.font.icon.medium
                        }

                        StyledText {
                            text: qsTr("Preferences")
                            color: Colours.palette.m3onSurface
                            font: Tokens.font.body.builders.large.weight(Font.Bold).build()
                            Layout.fillWidth: true
                        }

                        IconButton {
                            type: ButtonBase.Text
                            icon: "close"
                            onClicked: root.expanded = false
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        spacing: Tokens.spacing.small

                    // Pages, as an M3 expanded navigation rail down the left.
                    PreferencesNav {
                        Layout.preferredWidth: implicitWidth
                        Layout.fillHeight: true
                        currentIndex: root.currentCategory
                        pages: [
                            { label: qsTr("General"), icon: "tune" },
                            { label: qsTr("View"), icon: "grid_view" },
                            { label: qsTr("Menu"), icon: "menu" },
                            { label: qsTr("Tools"), icon: "terminal" },
                            { label: qsTr("Shortcuts"), icon: "keyboard" },
                            { label: qsTr("Sidebar"), icon: "bookmarks" }
                        ]
                        onSelected: index => {
                            root.currentCategory = index;
                            if (index !== 4) shortcutsTab.abortRecorder();
                        }
                    }

                    // The pages sit in a lower container, apart from the rail.
                    StyledRect {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: Tokens.rounding.large
                        color: Colours.tPalette.m3surfaceContainerLow
                        ttyFrame: true

                    // Sliding Content Area
                    Item {
                        id: contentArea
                        anchors.fill: parent
                        anchors.margins: Tokens.padding.large
                        clip: true

                        Column {
                            id: pagesRow
                            width: contentArea.width
                            height: contentArea.height * 6
                            y: -root.currentCategory * contentArea.height

                            Behavior on y {
                                Anim {
                                    type: Anim.DefaultSpatial
                                }
                            }

                            // --- TAB 0: General & Startup ---
                            VerticalFadeFlickable {
                                id: tab0Flickable
                                width: contentArea.width
                                height: contentArea.height
                                contentWidth: width
                                contentHeight: tab0Col.implicitHeight + Tokens.padding.medium
                                clip: true
                                fadeAmount: 0.08
                                boundsBehavior: Flickable.StopAtBounds

                                Controls.ScrollBar.vertical: StyledScrollBar {
                                    flickable: tab0Flickable
                                }

                                ColumnLayout {
                                    id: tab0Col
                                    width: tab0Flickable.width
                                    spacing: Tokens.spacing.medium

                                    StyledText {
                                        text: qsTr("Appearance")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    SelectRow {
                                        first: true
                                        last: true
                                        label: qsTr("Style")
                                        subtext: {
                                            if (Colours.style !== 0)
                                                return qsTr("Material 3 Expressive, or drawn like a terminal");
                                            if (!Colours.kiiteAvailable)
                                                return qsTr("KiiteShell isn't set up, so Material 3");
                                            return Colours.tty ? qsTr("KiiteShell is using TTY") : qsTr("KiiteShell is using Material 3");
                                        }
                                        menuItems: root.styleItems
                                        active: root.styleItems[Colours.style]
                                        onSelected: item => Colours.style = root.styleItems.indexOf(item)
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Startup Location")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    SelectRow {
                                        first: true
                                        last: !(AppController.defaultStartupDirectory !== "home" && AppController.defaultStartupDirectory !== "last")
                                        label: qsTr("Startup Directory")
                                        subtext: qsTr("Initial directory opened on application launch")
                                        menuItems: root.startupItems
                                        active: root.startupItems[root.startupIndex()]
                                        onSelected: item => {
                                            const v = root.startupValues[root.startupItems.indexOf(item)];
                                            if (v === "custom") {
                                                if (AppController.defaultStartupDirectory === "home" || AppController.defaultStartupDirectory === "last") {
                                                    AppController.defaultStartupDirectory = FileUtils.home;
                                                }
                                            } else {
                                                AppController.defaultStartupDirectory = v;
                                            }
                                        }
                                    }

                                    // Custom path input
                                    StyledRect {
                                        visible: AppController.defaultStartupDirectory !== "home" && AppController.defaultStartupDirectory !== "last"
                                        Layout.fillWidth: true
                                        implicitHeight: 42
                                        radius: Tokens.rounding.medium
                                        color: Colours.tPalette.m3surfaceContainerHighest

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: Tokens.padding.medium
                                            anchors.rightMargin: Tokens.padding.small
                                            spacing: Tokens.spacing.small

                                            MaterialIcon {
                                                text: "folder"
                                                color: Colours.palette.m3primary
                                                fontStyle: Tokens.font.icon.small
                                            }

                                            TextInput {
                                                id: customPathInput
                                                Layout.fillWidth: true
                                                text: AppController.defaultStartupDirectory
                                                color: Colours.palette.m3onSurface
                                                font: Tokens.font.body.small
                                                selectByMouse: true
                                                onEditingFinished: {
                                                    if (text.trim().length > 0) {
                                                        AppController.defaultStartupDirectory = text.trim();
                                                    }
                                                }
                                            }
                                        }
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("File Display & Navigation")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        ToggleRow {
                                            first: true
                                            iconName: "visibility"
                                            text: qsTr("Show Hidden Files and Folders")
                                            subtext: qsTr("Display hidden dotfiles in views (Ctrl+H)")
                                            checked: AppController.showHidden
                                            onToggled: AppController.showHidden = checked
                                        }

                                        ToggleRow {
                                            iconName: "opacity"
                                            text: qsTr("Opaque Hidden Files and Folders")
                                            subtext: qsTr("Make hidden dotfiles opaque instead of using lower opacity")
                                            disabled: !AppController.showHidden
                                            checked: AppController.opaqueHidden
                                            onToggled: AppController.opaqueHidden = checked
                                        }

                                        ToggleRow {
                                            iconName: "hard_drive_2"
                                            text: qsTr("Show Free Space")
                                            subtext: qsTr("Report the space left on the current volume in the status bar")
                                            checked: AppController.showFreeSpace
                                            onToggled: AppController.showFreeSpace = checked
                                        }

                                        ToggleRow {
                                            iconName: "delete_forever"
                                            text: qsTr("Confirm Permanent Deletion")
                                            subtext: qsTr("Ask before deleting files without using the trash (Shift+Delete)")
                                            checked: AppController.confirmPermanentDelete
                                            onToggled: AppController.confirmPermanentDelete = checked
                                        }

                                        ToggleRow {
                                            iconName: "account_tree"
                                            text: qsTr("Expandable Folders")
                                            subtext: qsTr("Unfold a folder in place in the details view instead of opening it")
                                            checked: AppController.expandableFolders
                                            onToggled: AppController.expandableFolders = checked
                                        }

                                        ToggleRow {
                                            iconName: "keyboard"
                                            text: qsTr("Vim Motions")
                                            subtext: qsTr("Move with H, J, K and L instead of jumping to those letters")
                                            checked: AppController.vimMotions
                                            onToggled: AppController.vimMotions = checked
                                        }

                                        ToggleRow {
                                            iconName: "folder_managed"
                                            text: qsTr("Remember View per Folder")
                                            subtext: qsTr("Keep the view mode and sort order each folder was last left in")
                                            checked: AppController.directorySpecificViews
                                            onToggled: AppController.directorySpecificViews = checked
                                        }

                                        RowButton {
                                            visible: AppController.directorySpecificViews
                                            icon: "history_toggle_off"
                                            text: qsTr("Forget Saved Folder Views")
                                            subtext: qsTr("Go back to the default view in every folder")
                                            onClicked: AppController.forgetDirectoryViews()
                                        }

                                        ToggleRow {
                                            iconName: "tab_duplicate"
                                            text: qsTr("Restore Tabs on Startup")
                                            subtext: qsTr("Reopen the tabs that were open when the window was last closed")
                                            checked: AppController.restoreTabs
                                            onToggled: AppController.restoreTabs = checked
                                        }

                                        ToggleRow {
                                            iconName: "delete"
                                            text: qsTr("Confirm Move to Trash")
                                            subtext: qsTr("Ask before moving files to the trash")
                                            checked: AppController.confirmMoveToTrash
                                            onToggled: AppController.confirmMoveToTrash = checked
                                        }

                                        ToggleRow {
                                            iconName: "image"
                                            text: qsTr("Show Thumbnails")
                                            subtext: qsTr("Preview images and videos instead of generic icons")
                                            checked: AppController.thumbnailsEnabled
                                            onToggled: AppController.thumbnailsEnabled = checked
                                        }

                                        ToggleRow {
                                            iconName: "mouse"
                                            text: qsTr("Single-Click Activation")
                                            subtext: qsTr("Single click opens files; hover over items to select")
                                            checked: AppController.singleClick
                                            onToggled: AppController.singleClick = checked
                                        }

                                        ToggleRow {
                                            last: true
                                            iconName: "pan_tool_alt"
                                            text: qsTr("Drag to Scroll")
                                            subtext: qsTr("Left-drag scrolls, right-drag selects. Off: left-drag selects, right-drag scrolls")
                                            checked: AppController.dragToScroll
                                            onToggled: AppController.dragToScroll = checked
                                        }
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("File Transfers")
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    SelectRow {
                                        first: true
                                        last: FileOperations.transferEngine !== 2
                                        label: qsTr("Copy and Move With")
                                        subtext: FileOperations.transferEngine === 1
                                            ? qsTr("rsync with checksum verification (needs rsync installed)")
                                            : FileOperations.transferEngine === 2
                                                ? qsTr("Your command; %F is replaced by the files, %d by the destination folder")
                                                : qsTr("Atlas copies files itself, with progress")
                                        menuItems: root.transferEngineItems
                                        active: root.transferEngineItems[FileOperations.transferEngine]
                                        onSelected: item => FileOperations.transferEngine = root.transferEngineItems.indexOf(item)
                                    }

                                    // Custom transfer command input
                                    StyledRect {
                                        visible: FileOperations.transferEngine === 2
                                        Layout.fillWidth: true
                                        implicitHeight: 42
                                        radius: Tokens.rounding.medium
                                        color: Colours.tPalette.m3surfaceContainerHighest

                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.leftMargin: Tokens.padding.medium
                                            anchors.rightMargin: Tokens.padding.small
                                            spacing: Tokens.spacing.small

                                            MaterialIcon {
                                                text: "terminal"
                                                color: Colours.palette.m3primary
                                                fontStyle: Tokens.font.icon.small
                                            }

                                            TextInput {
                                                id: customTransferInput
                                                Layout.fillWidth: true
                                                text: FileOperations.customCommand
                                                color: Colours.palette.m3onSurface
                                                font: Tokens.font.body.small
                                                selectByMouse: true
                                                clip: true
                                                onEditingFinished: FileOperations.customCommand = text.trim()

                                                StyledText {
                                                    anchors.verticalCenter: parent.verticalCenter
                                                    visible: customTransferInput.text.length === 0
                                                    text: "cp -r --reflink=auto %F %d"
                                                    color: Colours.palette.m3outline
                                                    font: Tokens.font.body.small
                                                }
                                            }
                                        }
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Scroll Sensitivity")
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    ConnectedRect {
                                        first: true
                                        last: true
                                        Layout.fillWidth: true
                                        implicitHeight: scrollColumn.implicitHeight + Tokens.padding.largeIncreased + Tokens.padding.large

                                        ColumnLayout {
                                            id: scrollColumn

                                            anchors.fill: parent
                                            anchors.margins: Tokens.padding.largeIncreased
                                            anchors.topMargin: Tokens.padding.large
                                            spacing: Tokens.spacing.medium

                                            RowLayout {
                                                Layout.fillWidth: true
                                                spacing: Tokens.spacing.small

                                                MaterialIcon {
                                                    text: "speed"
                                                    color: Colours.palette.m3onSurfaceVariant
                                                    fontStyle: Tokens.font.icon.medium
                                                }

                                                StyledText {
                                                    Layout.leftMargin: Tokens.spacing.extraSmall
                                                    text: qsTr("Scroll Speed")
                                                    color: Colours.palette.m3onSurface
                                                    font: Tokens.font.body.small
                                                    elide: Text.ElideRight
                                                }

                                                IconButton {
                                                    type: ButtonBase.Text
                                                    icon: "restart_alt"
                                                    font: Tokens.font.icon.small
                                                    opacity: Math.abs(AppController.scrollSpeed - 1.0) >= 0.05 ? 1 : 0
                                                    enabled: opacity > 0.01
                                                    onClicked: AppController.resetScrollSpeed()

                                                    Behavior on opacity {
                                                        Anim { type: Anim.FastEffects }
                                                    }
                                                }

                                                Item {
                                                    Layout.fillWidth: true
                                                }

                                                StyledText {
                                                    text: qsTr("%1x").arg(AppController.scrollSpeed.toFixed(1))
                                                    color: Colours.palette.m3outline
                                                    font: Tokens.font.body.small
                                                }
                                            }

                                            StyledSlider {
                                                Layout.fillWidth: true
                                                implicitHeight: Tokens.padding.medium * 2

                                                from: 0.5
                                                to: 2.5
                                                value: AppController.scrollSpeed
                                                onInteraction: v => {
                                                    AppController.scrollSpeed = Math.round(v * 10) / 10;
                                                }
                                            }
                                        }
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Thumbnail Generation")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                        opacity: AppController.thumbnailsEnabled ? 1 : 0.4
                                    }

                                    SelectRow {
                                        first: true
                                        last: true
                                        label: qsTr("Thumbnail Size Limit")
                                        subtext: qsTr("Maximum file size for preview thumbnail generation")
                                        enabled: AppController.thumbnailsEnabled
                                        opacity: enabled ? 1 : 0.4
                                        menuItems: root.thumbSizeItems
                                        active: root.thumbSizeItems[Math.max(0, root.thumbSizeValues.indexOf(AppController.thumbnailMaxMb))]
                                        onSelected: item => AppController.thumbnailMaxMb = root.thumbSizeValues[root.thumbSizeItems.indexOf(item)]
                                    }

                                    Item { implicitHeight: 4 }

                                    // Papirus folder colours: offered only when Papirus is the
                                    // icon theme in use and papirus-folders is installed.
                                    StyledText {
                                        visible: PapirusWatcher.isAvailable && PapirusWatcher.isThemeActive
                                        text: qsTr("Theme & Icons")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    ColumnLayout {
                                        visible: PapirusWatcher.isAvailable && PapirusWatcher.isThemeActive
                                        Layout.fillWidth: true
                                        spacing: 2

                                        ToggleRow {
                                            first: true
                                            last: !PapirusWatcher.enabled
                                            iconName: "folder_special"
                                            text: qsTr("Papirus Folder Colours")
                                            subtext: qsTr("Follow papirus-folders and reload icons when the folder colour changes")
                                            checked: PapirusWatcher.enabled
                                            onToggled: PapirusWatcher.enabled = checked
                                        }

                                        ConnectedRect {
                                            last: true
                                            visible: PapirusWatcher.enabled
                                            Layout.fillWidth: true
                                            implicitHeight: 52

                                            RowLayout {
                                                anchors.fill: parent
                                                anchors.leftMargin: Tokens.padding.medium
                                                anchors.rightMargin: Tokens.padding.medium
                                                spacing: Tokens.spacing.medium

                                                StyledText {
                                                    Layout.fillWidth: true
                                                    Layout.alignment: Qt.AlignVCenter
                                                    text: qsTr("Active folder colour: %1").arg(PapirusWatcher.currentColor)
                                                    color: Colours.palette.m3onSurfaceVariant
                                                    font: Tokens.font.label.small
                                                    elide: Text.ElideRight
                                                }

                                                IconTextButton {
                                                    type: ButtonBase.Tonal
                                                    icon: "refresh"
                                                    text: qsTr("Reload")
                                                    Layout.alignment: Qt.AlignVCenter
                                                    onClicked: PapirusWatcher.reload()
                                                }
                                            }
                                        }
                                    }

                                    Item { implicitHeight: Tokens.padding.small }
                                }
                            }

                            // --- TAB 1: View & Sorting Defaults ---
                            VerticalFadeFlickable {
                                id: tab1Flickable
                                width: contentArea.width
                                height: contentArea.height
                                contentWidth: width
                                contentHeight: tab1Col.implicitHeight + Tokens.padding.medium
                                clip: true
                                fadeAmount: 0.08
                                boundsBehavior: Flickable.StopAtBounds

                                Controls.ScrollBar.vertical: StyledScrollBar {
                                    flickable: tab1Flickable
                                }

                                ColumnLayout {
                                    id: tab1Col
                                    width: tab1Flickable.width
                                    spacing: Tokens.spacing.medium

                                    StyledText {
                                        text: qsTr("Layout & View Mode")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    SelectRow {
                                        first: true
                                        last: true
                                        label: qsTr("Default View Mode")
                                        subtext: qsTr("Initial view layout when opening directories")
                                        menuItems: root.viewModeItems
                                        active: root.viewModeItems[Math.max(0, root.viewModeValues.indexOf(AppController.defaultViewMode))]
                                        onSelected: item => AppController.defaultViewMode = root.viewModeValues[root.viewModeItems.indexOf(item)]
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Details View Columns")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    ButtonGroup {
                                        Layout.fillWidth: true

                                        ButtonGroupItem {
                                            icon: "straighten"
                                            text: qsTr("Size")
                                            checked: AppController.showSizeColumn
                                            onClicked: AppController.showSizeColumn = !AppController.showSizeColumn
                                        }

                                        ButtonGroupItem {
                                            icon: "category"
                                            text: qsTr("Type")
                                            checked: AppController.showTypeColumn
                                            onClicked: AppController.showTypeColumn = !AppController.showTypeColumn
                                        }

                                        ButtonGroupItem {
                                            icon: "schedule"
                                            text: qsTr("Date Modified")
                                            checked: AppController.showDateColumn
                                            onClicked: AppController.showDateColumn = !AppController.showDateColumn
                                        }

                                        ButtonGroupItem {
                                            icon: "lock"
                                            text: qsTr("Permissions")
                                            checked: AppController.showPermissionsColumn
                                            onClicked: AppController.showPermissionsColumn = !AppController.showPermissionsColumn
                                        }
                                    }

                                    StyledText {
                                        Layout.fillWidth: true
                                        text: qsTr("The name column is always shown")
                                        color: Colours.palette.m3onSurfaceVariant
                                        font: Tokens.font.label.small
                                        elide: Text.ElideRight
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Date & Time")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    SelectRow {
                                        first: true
                                        last: true
                                        label: qsTr("Show Item Count for Folders")
                                        subtext: qsTr("Counting reads every folder in the listing, which is slow over a network")
                                        menuItems: root.folderCountItems
                                        active: root.folderCountItems[Math.max(0, root.folderCountValues.indexOf(AppController.folderItemCount))]
                                        onSelected: item => AppController.folderItemCount = root.folderCountValues[root.folderCountItems.indexOf(item)]
                                    }

                                    Item { implicitHeight: 4 }

                                    SelectRow {
                                        first: true
                                        last: AppController.dateFormat !== 3
                                        label: qsTr("Date Format")
                                        subtext: qsTr("Format: %1").arg(FileUtils.formatDateTime(new Date(), AppController.dateFormat))
                                        menuItems: root.dateFormatItems
                                        active: root.dateFormatItems[Math.max(0, root.dateFormatValues.indexOf(AppController.dateFormat))]
                                        onSelected: item => AppController.dateFormat = root.dateFormatValues[root.dateFormatItems.indexOf(item)]
                                    }

                                    StyledRect {
                                        visible: AppController.dateFormat === 3
                                        Layout.fillWidth: true
                                        implicitHeight: 42
                                        topLeftRadius: Tokens.rounding.extraSmall
                                        topRightRadius: Tokens.rounding.extraSmall
                                        bottomLeftRadius: Tokens.rounding.large
                                        bottomRightRadius: Tokens.rounding.large
                                        color: Colours.tPalette.m3surfaceContainer

                                        TextInput {
                                            id: customDateInput
                                            anchors.fill: parent
                                            anchors.leftMargin: Tokens.padding.largeIncreased
                                            anchors.rightMargin: Tokens.padding.largeIncreased
                                            verticalAlignment: TextInput.AlignVCenter
                                            text: AppController.customDateFormat
                                            color: Colours.palette.m3onSurface
                                            font: Tokens.font.body.small
                                            selectByMouse: true
                                            clip: true
                                            onEditingFinished: AppController.customDateFormat = text
                                        }
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Sidebar Navigation")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        SelectRow {
                                            first: true
                                            label: qsTr("Sidebar Icon Size")
                                            subtext: qsTr("Size of icons in the navigation sidebar")
                                            menuItems: root.iconSizeItems
                                            active: root.iconSizeItems[Math.max(0, root.iconSizeValues.indexOf(AppController.placesIconSize))]
                                            onSelected: item => AppController.placesIconSize = root.iconSizeValues[root.iconSizeItems.indexOf(item)]
                                        }

                                        ToggleRow {
                                            last: true
                                            iconName: "cloud"
                                            text: qsTr("Show Network Section")
                                            subtext: qsTr("Display remote servers and network locations in sidebar")
                                            checked: AppController.showNetworkSection
                                            onToggled: AppController.showNetworkSection = checked
                                        }
                                    }

                                    Item { implicitHeight: 4 }

                                    StyledText {
                                        text: qsTr("Sorting & Organization")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        SelectRow {
                                            first: true
                                            label: qsTr("Default Sort Field")
                                            subtext: qsTr("Primary criterion for sorting file entries")
                                            menuItems: root.sortFieldItems
                                            active: root.sortFieldItems[Math.max(0, root.sortFieldValues.indexOf(AppController.defaultSortField))]
                                            onSelected: item => AppController.defaultSortField = root.sortFieldValues[root.sortFieldItems.indexOf(item)]
                                        }

                                        SelectRow {
                                            label: qsTr("Sort Direction")
                                            subtext: AppController.defaultSortOrder === 0 ? qsTr("A to Z, smallest and oldest first") : qsTr("Z to A, largest and newest first")
                                            menuItems: root.sortOrderItems
                                            active: root.sortOrderItems[AppController.defaultSortOrder === 0 ? 0 : 1]
                                            onSelected: item => AppController.defaultSortOrder = root.sortOrderItems.indexOf(item)
                                        }

                                        ToggleRow {
                                            iconName: "folder"
                                            text: qsTr("Folders First")
                                            subtext: qsTr("Always display folders above files when sorting")
                                            checked: AppController.showDirsFirst
                                            onToggled: AppController.showDirsFirst = checked
                                        }

                                        ToggleRow {
                                            last: true
                                            iconName: "match_case"
                                            text: qsTr("Case-Sensitive Sorting")
                                            subtext: qsTr("Sort uppercase names before lowercase ones instead of mixing them")
                                            checked: AppController.caseSensitiveSort
                                            onToggled: AppController.caseSensitiveSort = checked
                                        }

                                    }

                                    Item { implicitHeight: Tokens.padding.small }
                                }
                            }

                            // --- TAB 2: Context Menu Customization ---
                            VerticalFadeFlickable {
                                id: tab2Flickable
                                width: contentArea.width
                                height: contentArea.height
                                contentWidth: width
                                contentHeight: tab2Col.implicitHeight + Tokens.padding.medium
                                clip: true
                                fadeAmount: 0.08
                                boundsBehavior: Flickable.StopAtBounds

                                Controls.ScrollBar.vertical: StyledScrollBar {
                                    flickable: tab2Flickable
                                }

                                ColumnLayout {
                                    id: tab2Col
                                    width: tab2Flickable.width
                                    spacing: Tokens.spacing.medium

                                    StyledText {
                                        text: qsTr("Context Menu Visibility")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    StyledText {
                                        text: qsTr("Customize which items and submenus appear in right-click context menus.")
                                        color: Colours.palette.m3onSurfaceVariant
                                        font: Tokens.font.body.small
                                        Layout.fillWidth: true
                                        wrapMode: Text.WordWrap
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 2

                                        // Secondary Code Editor Toggle
                                        ToggleRow {
                                            first: true
                                            iconName: "code"
                                            text: qsTr("Secondary Code Editor")
                                            subtext: qsTr("Show detected editor like VS Code or VSCodium under Open")
                                            checked: AppController.menuShowSecondaryEditor
                                            onToggled: AppController.menuShowSecondaryEditor = checked
                                        }

                                        // Upload Online Toggle
                                        ToggleRow {
                                            iconName: "cloud_upload"
                                            text: qsTr("Upload Online")
                                            subtext: qsTr("Upload directly to Catbox and Litterbox")
                                            checked: AppController.menuShowUploadOnline
                                            onToggled: AppController.menuShowUploadOnline = checked
                                        }

                                        // Send To Submenu Toggle
                                        ToggleRow {
                                            iconName: "send"
                                            text: qsTr("Send To Submenu")
                                            subtext: qsTr("Include sharing destinations and external targets")
                                            checked: AppController.menuShowSendTo
                                            onToggled: AppController.menuShowSendTo = checked
                                        }

                                        // Compress & Archive Toggle
                                        ToggleRow {
                                            iconName: "archive"
                                            text: qsTr("Compress & Archive")
                                            subtext: qsTr("Archive presets and extraction tools")
                                            checked: AppController.menuShowCompress
                                            onToggled: AppController.menuShowCompress = checked
                                        }

                                        // Create Symlink Toggle
                                        ToggleRow {
                                            iconName: "link"
                                            text: qsTr("Symlinks")
                                            subtext: qsTr("Show Create Symlink and Paste as Symlink")
                                            checked: AppController.menuShowSymlink
                                            onToggled: AppController.menuShowSymlink = checked
                                        }

                                        // Open in Terminal Toggle
                                        ToggleRow {
                                            iconName: "terminal"
                                            text: qsTr("Open in Terminal")
                                            subtext: qsTr("Launch default terminal emulator in directory")
                                            checked: AppController.menuShowTerminal
                                            onToggled: AppController.menuShowTerminal = checked
                                        }

                                        // Permanent Delete Toggle
                                        ToggleRow {
                                            last: true
                                            iconName: "delete"
                                            text: qsTr("Delete Actions")
                                            subtext: qsTr("Show Move to Trash and Delete Permanently")
                                            checked: AppController.menuShowDelete
                                            onToggled: AppController.menuShowDelete = checked
                                        }
                                    }

                                    Item { implicitHeight: Tokens.padding.small }
                                }
                            }

                            // --- TAB 3: Custom Scripts & Tools ---
                            VerticalFadeFlickable {
                                id: tab3Flickable
                                width: contentArea.width
                                height: contentArea.height
                                contentWidth: width
                                contentHeight: tab3Col.implicitHeight + Tokens.padding.medium
                                clip: true
                                fadeAmount: 0.08
                                boundsBehavior: Flickable.StopAtBounds

                                Controls.ScrollBar.vertical: StyledScrollBar {
                                    flickable: tab3Flickable
                                }

                                ColumnLayout {
                                    id: tab3Col
                                    width: tab3Flickable.width
                                    spacing: Tokens.spacing.medium

                                    StyledText {
                                        text: qsTr("Custom Context Actions & Scripts")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    StyledText {
                                        text: qsTr("Atlas supports custom scripts and action entries in your context menu. Place executable scripts in the scripts directory to run custom commands with selected files.")
                                        color: Colours.palette.m3onSurfaceVariant
                                        font: Tokens.font.body.small
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                    }

                                    // Open Scripts Directory Card
                                    RowButton {
                                        first: true
                                        last: true
                                        icon: "folder_special"
                                        text: qsTr("Open Scripts Folder")
                                        subtext: qsTr("~/.local/share/atlas/scripts/ (Also supports Nautilus scripts)")
                                        trailingIcon: "open_in_new"
                                        onClicked: AppIntegration.openScriptsFolder()
                                    }

                                    StyledText {
                                        text: qsTr("Terminal Panel")
                                        Layout.topMargin: Tokens.spacing.small
                                        color: Colours.palette.m3primary
                                        font: Tokens.font.label.large
                                    }

                                    StyledText {
                                        text: EmbeddedTerminal.available
                                            ? qsTr("F4 opens a terminal under the files, in the current folder. Choose the shell it runs, or any command to start with, such as tmux.")
                                            : qsTr("Install qmltermwidget to open a terminal under the files with F4. Until then, F4 opens your terminal app.")
                                        color: Colours.palette.m3onSurfaceVariant
                                        font: Tokens.font.body.small
                                        wrapMode: Text.WordWrap
                                        Layout.fillWidth: true
                                    }

                                    StyledTextField {
                                        Layout.fillWidth: true
                                        visible: EmbeddedTerminal.available
                                        leadingIcon: "terminal"
                                        placeholderText: EmbeddedTerminal.defaultShell
                                        supportingText: qsTr("Empty uses your login shell. Applies to the next shell the panel starts.")
                                        text: EmbeddedTerminal.shellCommand
                                        onEditingFinished: EmbeddedTerminal.shellCommand = text
                                    }

                                    Item { implicitHeight: Tokens.padding.small }
                                }
                            }

                            // --- TAB 4: Shortcuts ---
                            ShortcutsTab {
                                id: shortcutsTab
                                width: contentArea.width
                                height: contentArea.height
                            }

                            // --- TAB 5: Places & Devices ---
                            PlacesPage {
                                id: placesPage
                                width: contentArea.width
                                height: contentArea.height
                                onEditPlaceRequested: (idx, name, path, iconName, custom) => {
                                    root.expanded = false;
                                    root.editPlaceRequested(idx, name, path, iconName, custom);
                                }

                                Connections {
                                    target: root
                                    function onCurrentCategoryChanged() {
                                        if (root.currentCategory === root.placesPage)
                                            placesPage.refreshDevices();
                                    }
                                    function onExpandedChanged() {
                                        if (root.expanded && root.currentCategory === root.placesPage)
                                            placesPage.refreshDevices();
                                    }
                                }
                            }
                        }
                    }
                    }
                    }

                    // Bottom Action Buttons
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Tokens.spacing.small

                        Item { Layout.fillWidth: true }

                        // Cancel Button
                        TextButton {
                            type: ButtonBase.Text
                            text: qsTr("Cancel")
                            onClicked: {
                                root.expanded = false;
                                shortcutsTab.abortRecorder();
                            }
                        }

                        // Done Button
                        TextButton {
                            type: ButtonBase.Filled
                            text: qsTr("Done")
                            onClicked: {
                                root.expanded = false;
                                shortcutsTab.abortRecorder();
                            }
                        }
                    }
                }
            }
        }
    }
}
