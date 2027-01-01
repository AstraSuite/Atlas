// Adapted from caelestia-shell (30089ef7, components/filedialog/FolderContents.qml, the
// empty-folder Loader), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.
//
// Atlas keeps its trash and search variants and the new-item buttons, and never
// closes the window at the end of the clicking joke: the folder fades out and
// comes back.

import QtQuick
import QtQuick.Layouts
import AtlasShapes
import "../"
import "../controls"
import atlas

MouseArea {
    id: root

    property string path: ""
    property bool isSearching: false
    property string searchQuery: ""
    // Set when the folder could not be listed (refused connection, no access, ...).
    property string errorString: ""
    readonly property bool isError: errorString.length > 0
    readonly property bool isTrash: !isError && (path.indexOf("/Trash") !== -1 || path.indexOf("trash:") !== -1)
    readonly property bool isPlain: !isError && !isTrash && !isSearching

    property int clicks
    property int exitTrigger

    signal createFolder()
    signal createFile()
    signal paste()

    anchors.centerIn: parent
    width: Math.min(460, parent.width - 32)
    implicitHeight: col.implicitHeight

    onPressed: if (root.isPlain) clicks++
    onPathChanged: {
        clicks = 0;
        exitTrigger = 0;
        opacity = 1;
    }

    opacity: clicks > 10 && clicks < 15 ? 0 : 1

    Behavior on opacity {
        Anim {
            type: Anim.SlowEffects
        }
    }

    Timer {
        id: exitTimer

        running: root.clicks >= 16
        interval: Tokens.anim.durations.expressiveFastEffects + Tokens.anim.durations.expressiveDefaultEffects
        onTriggered: {
            if (root.exitTrigger === 0) {
                interval = 300;
                running = true;
            } else if (root.exitTrigger === 1) {
                root.opacity = 0;
                interval = 3000;
                running = true;
            } else {
                // caelestia closes its dialog here; a file manager just lets
                // the folder come back.
                root.clicks = 0;
                root.exitTrigger = -1;
                root.opacity = Qt.binding(() => root.clicks > 10 && root.clicks < 15 ? 0 : 1);
            }
            root.exitTrigger++;
        }
    }

    ColumnLayout {
        id: col

        anchors.left: parent.left
        anchors.right: parent.right
        spacing: Tokens.spacing.extraSmall

        MaterialShape {
            Layout.alignment: Qt.AlignHCenter
            color: Colours.tPalette.m3surfaceContainerHigh
            shape: MaterialShape.Ghostish
            implicitSize: noFilesIcon.implicitHeight + Tokens.padding.large * 2

            MaterialIcon {
                id: noFilesIcon

                anchors.centerIn: parent
                text: root.isError ? "folder_off" : root.isTrash ? "delete" : (root.isSearching ? "search_off" : "folder_open")
                color: Colours.palette.m3onSurfaceVariant
                fontStyle: Tokens.font.icon.extraLarge
            }

            Behavior on color {
                CAnim {}
            }
        }

        StyledText {
            Layout.topMargin: Tokens.spacing.small
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: {
                if (root.isError)
                    return qsTr("Couldn't open this folder");
                if (root.isTrash)
                    return qsTr("Trash is empty");
                if (root.isSearching)
                    return qsTr("No matching files");
                if (root.clicks >= 12)
                    return qsTr("This folder is done with you");
                if (root.clicks >= 6)
                    return qsTr("This folder is annoyed");
                return qsTr("This folder is empty");
            }
            color: Colours.palette.m3onSurfaceVariant
            font: Tokens.font.title.medium
            animate: true
        }

        StyledText {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            text: {
                if (root.isError)
                    return root.errorString;
                if (root.isTrash)
                    return qsTr("Items you delete are kept here until you empty the trash.");
                if (root.isSearching)
                    return qsTr("Nothing here matches \"%1\".").arg(root.searchQuery);
                if (root.clicks >= 16)
                    return qsTr("You win. I'm out.");
                if (root.clicks >= 12)
                    return qsTr("Why are you still here?? Go touch some grass.");
                if (root.clicks >= 8)
                    return qsTr("I really will leave...");
                if (root.clicks >= 6)
                    return qsTr("That's it, I'm leaving.");
                if (root.clicks >= 3)
                    return qsTr("Stop clicking me. Can't a folder be empty in peace?");
                if (root.clicks >= 1)
                    return qsTr("Hey. There really is nothing here...");
                return qsTr("Nothing to see here... I mean it, really.");
            }
            color: Colours.palette.m3outline
            font: Tokens.font.body.medium
            animate: true
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Tokens.spacing.large
            spacing: Tokens.spacing.small
            visible: root.isPlain

            IconTextButton {
                type: TextButton.Tonal
                isRound: true
                icon: "create_new_folder"
                text: qsTr("New Folder")
                onClicked: root.createFolder()
            }

            IconTextButton {
                type: TextButton.Tonal
                isRound: true
                icon: "note_add"
                text: qsTr("New File")
                onClicked: root.createFile()
            }
        }
    }
}
