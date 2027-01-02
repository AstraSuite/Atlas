import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

StyledRect {
    id: root

    required property var activeModel
    property var activeTab: null
    property int selectedCount: 0
    property string selectedName: ""
    property string selectedSizeFormatted: ""
    // The one selected file or folder, if exactly one is selected.
    property var selectedEntry: null
    property real zoomLevel: 80
    // The file chooser: no git or operations buttons, and its own buttons
    // (file types, Select, Cancel) at the end instead.
    property bool picker: false
    property alias trailing: trailingRow.data
    // Shown in place of the folder summary, e.g. the chooser's warnings.
    property string message: ""
    signal zoomChanged(real level)
    signal gitRequested()
    signal operationsRequested()

    // caelestia's DialogButtons split its label with " | "; TTY draws the
    // status bar as a status line split by │.
    readonly property string sep: Colours.tty ? "  │  " : " | "

    // caelestia-shell's DialogButtons label, with the folder's summary when
    // nothing is selected.
    readonly property string infoText: {
        const e = root.selectedEntry;
        if (root.selectedCount === 1 && e) {
            if (e.isDir)
                return qsTr("\"%1\"%2Folder").arg(e.name).arg(root.sep);
            return qsTr("\"%1\"%2%3%2%4").arg(e.name).arg(root.sep).arg(e.formattedSize).arg(e.mimeDescription);
        }
        if (root.selectedCount === 1 && root.selectedName.length > 0)
            return root.selectedSizeFormatted.length > 0 ? qsTr("\"%1\"%2%3").arg(root.selectedName).arg(root.sep).arg(root.selectedSizeFormatted) : qsTr("\"%1\"").arg(root.selectedName);
        if (root.selectedCount > 1)
            return root.selectedSizeFormatted.length > 0 ? qsTr("%1 selected%2%3").arg(root.selectedCount).arg(root.sep).arg(root.selectedSizeFormatted) : qsTr("%1 selected").arg(root.selectedCount);

        const parts = [];
        if (root.activeModel)
            parts.push(root.activeModel.count === 1 ? qsTr("1 item") : qsTr("%1 items").arg(root.activeModel.count));
        if (root.activeModel && root.activeModel.directorySizeFormatted.length > 0)
            parts.push(qsTr("%1 total").arg(root.activeModel.directorySizeFormatted));
        if (AppController.showFreeSpace && root.activeTab) {
            const free = FileUtils.freeSpaceFor(root.activeTab.currentPath);
            if (free.length > 0)
                parts.push(qsTr("%1 free").arg(free));
        }
        return parts.join(root.sep);
    }

    implicitHeight: statusRow.implicitHeight + (Colours.tty ? Tokens.padding.extraSmall : Tokens.padding.medium) * 2
    color: Colours.tty ? Colours.palette.m3surfaceContainerHigh : "transparent"

    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 1
        visible: Colours.tty
        color: Colours.palette.m3outlineVariant
    }

    RowLayout {
        id: statusRow

        anchors.fill: parent
        anchors.margins: Colours.tty ? Tokens.padding.extraSmall : Tokens.padding.medium
        anchors.leftMargin: 0
        spacing: Tokens.spacing.extraSmall

        StyledRect {
            visible: Colours.tty
            Layout.fillHeight: true
            implicitWidth: capText.implicitWidth + 20
            color: Colours.palette.m3primary

            StyledText {
                id: capText
                anchors.centerIn: parent
                text: "atlas"
                color: Colours.palette.m3onPrimary
                font: Tokens.font.label.medium
            }
        }

        // caelestia's DialogButtons info pill.
        StyledRect {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: Colours.tty ? Tokens.padding.medium : 0
            Layout.rightMargin: Tokens.spacing.small

            color: Colours.tty ? "transparent" : Colours.tPalette.m3surfaceContainerHigh
            radius: Tokens.rounding.full

            StyledText {
                anchors.left: parent.left
                anchors.right: zoomRow.left
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: Colours.tty ? 0 : Tokens.padding.large
                anchors.rightMargin: Tokens.spacing.small

                animate: true
                text: root.message.length > 0 ? root.message : root.infoText
                color: Colours.tty ? Colours.palette.m3onSurfaceVariant : Colours.palette.m3onSurface
                elide: Text.ElideRight
            }

            // Compact Zoom Slider with Material Icons
            RowLayout {
                id: zoomRow

                anchors.right: parent.right
                anchors.rightMargin: Colours.tty ? 0 : Tokens.padding.small
                anchors.verticalCenter: parent.verticalCenter
                spacing: Tokens.spacing.extraSmall

                // TTY: `zoom ████▌░░░ 96`, as KiiteShell labels its sliders
                StyledText {
                    visible: Colours.tty
                    text: qsTr("zoom")
                    color: Colours.palette.m3outline
                    font: Tokens.font.body.medium
                }

                IconButton {
                    visible: !Colours.tty
                    type: IconButton.Text
                    isRound: true
                    icon: "photo_size_select_small"
                    font: Tokens.font.icon.small
                    inactiveOnColour: zoomSlider.value <= 0.1 ? Colours.palette.m3primary : Colours.palette.m3onSurfaceVariant
                    onClicked: root.zoomChanged(48)

                    StyledToolTip {
                        text: qsTr("Small icons")
                        visible: parent.hovered
                        y: -height - Tokens.padding.extraSmall
                    }
                }
                StyledSlider {
                    id: zoomSlider
                    implicitWidth: 80
                    implicitHeight: 6
                    from: 0.0
                    to: 1.0
                    value: (root.zoomLevel - 48) / (180 - 48)

                    onInteraction: v => {
                        let level = 48 + v * (180 - 48);
                        root.zoomChanged(level);
                    }
                }

                StyledText {
                    visible: Colours.tty
                    text: Math.round(root.zoomLevel)
                    color: Colours.palette.m3onSurface
                    font: Tokens.font.body.medium
                }

                IconButton {
                    visible: !Colours.tty
                    type: IconButton.Text
                    isRound: true
                    icon: "photo_size_select_large"
                    font: Tokens.font.icon.small
                    inactiveOnColour: zoomSlider.value >= 0.9 ? Colours.palette.m3primary : Colours.palette.m3onSurfaceVariant
                    onClicked: root.zoomChanged(180)

                    StyledToolTip {
                        text: qsTr("Large icons")
                        visible: parent.hovered
                        y: -height - Tokens.padding.extraSmall
                    }
                }
            }
        }

        IconTextButton {
            visible: !root.picker && GitManager.isGitRepo && GitManager.branchName.length > 0
            Layout.fillHeight: true
            type: TextButton.Tonal
            isRound: true
            icon: "fork_right"
            text: GitManager.branchName
            font: Tokens.font.label.medium
            onClicked: root.gitRequested()

            Binding {
                target: GitManager
                property: "currentPath"
                value: root.activeTab ? root.activeTab.currentPath : ""
            }

            StyledToolTip {
                text: qsTr("Git branch: %1").arg(GitManager.branchName)
                visible: parent.hovered
                y: -height - Tokens.padding.extraSmall
            }
        }
        // TTY shows a running file operation as a text bar
        RowLayout {
            visible: Colours.tty && FileOperations.progress.running
            spacing: Tokens.spacing.small

            TtyBar {
                fraction: FileOperations.progress.progress
                cells: 10
            }

            StyledText {
                text: Math.round(FileOperations.progress.progress * 100) + "%"
                color: Colours.palette.m3onSurfaceVariant
                font: Tokens.font.label.medium
            }
        }

        // Operations / background activity
        IconButton {
            id: opsButton

            readonly property bool activityRunning: FileOperations.progress.running || CatboxUploader.isUploading || MediaTools.busy

            visible: !root.picker
            Layout.fillHeight: true
            implicitWidth: height
            type: IconButton.Tonal
            isRound: true
            icon: opsButton.activityRunning ? "" : "pending_actions"
            onClicked: root.operationsRequested()

            CircularIndicator {
                anchors.centerIn: parent
                size: 16
                strokeWidth: 2
                color: Colours.palette.m3onSecondaryContainer
                running: opsButton.activityRunning
                visible: running
            }

            StyledToolTip {
                text: opsButton.activityRunning ? qsTr("Operations in progress") : qsTr("Operations history")
                visible: parent.hovered
                y: -height - Tokens.padding.extraSmall
            }
        }

        RowLayout {
            id: trailingRow

            visible: children.length > 0
            Layout.fillHeight: true
            spacing: Tokens.spacing.extraSmall
        }
    }
}
