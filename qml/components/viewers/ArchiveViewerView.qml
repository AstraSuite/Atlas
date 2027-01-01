// An archive browser for the embedded viewer: walk the folders inside an
// archive and extract the chosen files and folders, or all of it.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../"
import "../controls"
import atlas

ColumnLayout {
    id: root

    property string path
    readonly property bool modified: false
    // Entry paths picked in the list.
    property var selected: []
    // Where the last extraction went, for the "Show" link.
    property string lastDestination
    property string message
    property bool messageIsError

    readonly property string archiveDir: path.substring(0, path.lastIndexOf("/")) || "/"

    signal showFolderRequested(string path)

    function focusEditor(): void {
        list.forceActiveFocus();
    }

    function toggle(entryPath: string, additive: bool): void {
        const s = additive ? selected.slice() : [];
        const at = s.indexOf(entryPath);
        if (at >= 0 && additive)
            s.splice(at, 1);
        else if (at < 0)
            s.push(entryPath);
        selected = s;
    }

    spacing: Tokens.spacing.small

    ArchiveModel {
        id: archive

        path: root.path
        onFolderChanged: root.selected = []
        onExtracted: (destination, count) => {
            root.lastDestination = destination;
            root.messageIsError = false;
            root.message = count === 1 ? qsTr("Extracted to %1").arg(FileUtils.shortenHome(destination)) : qsTr("Extracted %1 items to %2").arg(count).arg(FileUtils.shortenHome(destination));
        }
        onExtractFailed: error => {
            root.messageIsError = true;
            root.message = error;
        }
        onEntryReady: localPath => AppIntegration.openWithDefault(localPath)
    }

    // Toolbar: where we are inside the archive, and the extract buttons.
    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.spacing.small

        IconButton {
            type: IconButton.Tonal
            icon: "arrow_upward"
            disabled: archive.folder.length === 0
            onClicked: archive.up()
        }

        StyledText {
            Layout.fillWidth: true
            Layout.leftMargin: Tokens.spacing.small
            text: archive.folder.length > 0 ? "/ " + archive.folder.split("/").join(" / ") : qsTr("%n file(s), %1", "", archive.totalFiles).arg(FileUtils.formatSize(archive.totalSize))
            color: Colours.palette.m3onSurfaceVariant
            font: Tokens.font.label.large
            elide: Text.ElideMiddle
        }

        IconTextButton {
            type: ButtonBase.Tonal
            icon: "unarchive"
            text: root.selected.length > 0 ? qsTr("Extract %n Selected", "", root.selected.length) : qsTr("Extract Selected")
            disabled: root.selected.length === 0 || archive.extracting
            onClicked: archive.extract(root.selected, root.archiveDir)
        }

        IconTextButton {
            type: ButtonBase.Filled
            icon: "folder_zip"
            text: qsTr("Extract All")
            disabled: archive.extracting || archive.loading || archive.totalFiles === 0
            onClicked: archive.extract([], root.archiveDir)
        }
    }

    StyledRect {
        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Tokens.rounding.large
        color: "transparent"
        clip: true

        StyledText {
            anchors.centerIn: parent
            visible: archive.errorString.length > 0
            text: archive.errorString
            color: Colours.palette.m3error
        }

        CircularIndicator {
            anchors.centerIn: parent
            visible: archive.loading
            running: visible
        }

        ListView {
            id: list

            anchors.fill: parent
            model: archive
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            ScrollBar.vertical: StyledScrollBar {
                flickable: list
            }

            // The same connected tiles as the details view.
            delegate: Item {
                id: row

                required property int index
                required property string name
                required property string entryPath
                required property bool isDir
                required property real size
                required property var date

                readonly property bool isSelected: root.selected.indexOf(entryPath) >= 0
                readonly property real cornerRadius: isSelected ? Tokens.rounding.large : Tokens.rounding.extraSmall
                readonly property real topRadius: index === 0 ? Tokens.rounding.large : cornerRadius
                readonly property real bottomRadius: index === list.count - 1 ? Tokens.rounding.large : cornerRadius

                width: list.width
                implicitHeight: 44

                StyledRect {
                    id: tile

                    anchors.fill: parent
                    anchors.topMargin: 1
                    anchors.bottomMargin: 1
                    color: row.isSelected ? Colours.palette.m3primaryContainer : Colours.tPalette.m3surfaceContainer
                    topLeftRadius: row.topRadius
                    topRightRadius: row.topRadius
                    bottomLeftRadius: row.bottomRadius
                    bottomRightRadius: row.bottomRadius

                    Behavior on color {
                        CAnim {}
                    }
                }

                StateLayer {
                    anchors.fill: tile
                    topLeftRadius: tile.topLeftRadius
                    topRightRadius: tile.topRightRadius
                    bottomLeftRadius: tile.bottomLeftRadius
                    bottomRightRadius: tile.bottomRightRadius
                    color: row.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface

                    onClicked: mouse => root.toggle(row.entryPath, (mouse.modifiers & Qt.ControlModifier) !== 0)
                    onDoubleClicked: {
                        if (row.isDir)
                            archive.enter(row.name);
                        else
                            archive.openEntry(row.entryPath);
                    }
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: Tokens.padding.large
                    anchors.rightMargin: Tokens.padding.large
                    spacing: Tokens.spacing.medium

                    CachingIconImage {
                        implicitSize: 24
                        source: FileUtils.iconForFile(row.name, row.isDir, "")
                    }

                    StyledText {
                        Layout.fillWidth: true
                        text: row.name
                        color: row.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurface
                        font: Tokens.font.body.small
                        elide: Text.ElideMiddle
                    }

                    StyledText {
                        Layout.preferredWidth: 90
                        horizontalAlignment: Text.AlignRight
                        text: row.isDir ? "" : FileUtils.formatSize(row.size)
                        color: row.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3onSurfaceVariant
                        font: Tokens.font.body.small
                    }

                    StyledText {
                        Layout.preferredWidth: 150
                        horizontalAlignment: Text.AlignRight
                        text: row.date ? FileUtils.formatDateTime(row.date) : ""
                        color: row.isSelected ? Colours.palette.m3onPrimaryContainer : Colours.palette.m3outline
                        font: Tokens.font.body.small
                    }
                }
            }
        }
    }

    // What the last extraction did.
    RowLayout {
        Layout.fillWidth: true
        visible: root.message.length > 0 || archive.extracting
        spacing: Tokens.spacing.small

        MaterialIcon {
            text: archive.extracting ? "hourglass_top" : root.messageIsError ? "error" : "check_circle"
            color: root.messageIsError ? Colours.palette.m3error : Colours.palette.m3primary
        }

        StyledText {
            Layout.fillWidth: true
            text: archive.extracting ? qsTr("Extracting…") : root.message
            color: root.messageIsError ? Colours.palette.m3error : Colours.palette.m3onSurface
            font: Tokens.font.body.small
            elide: Text.ElideMiddle
        }

        TextButton {
            visible: !archive.extracting && !root.messageIsError && root.lastDestination.length > 0
            type: ButtonBase.Text
            text: qsTr("Show")
            onClicked: root.showFolderRequested(root.lastDestination)
        }
    }
}
