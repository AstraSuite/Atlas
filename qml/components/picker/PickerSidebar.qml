pragma ComponentBehavior: Bound

// Adapted from caelestia-shell (30089ef7, components/filedialog/Sidebar.qml), GPL-3.0-or-later.
// Copyright (c) the caelestia-shell contributors; see THIRD_PARTY_NOTICES.md.

import QtQuick
import QtQuick.Layouts
import QtCore

Item {
    id: root

    required property PickerState dState

    function location(loc: int): string {
        return FileUtils.toLocalFile(StandardPaths.writableLocation(loc));
    }

    implicitWidth: 230
    implicitHeight: inner.implicitHeight + Tokens.padding.medium * 2

    ColumnLayout {
        id: inner

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: Tokens.padding.medium
        spacing: Tokens.spacing.extraSmall

        StyledText {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: Tokens.padding.extraSmall / 2
            Layout.bottomMargin: Tokens.spacing.medium
            text: qsTr("Files")
            font: Tokens.font.title.medium
        }

        Place {
            path: root.location(StandardPaths.HomeLocation)
            icon: "home"
            label: qsTr("Home")
        }

        Place {
            path: root.location(StandardPaths.DesktopLocation)
            icon: "desktop_windows"
            label: qsTr("Desktop")
        }

        Place {
            path: root.location(StandardPaths.DocumentsLocation)
            icon: "description"
            label: qsTr("Documents")
        }

        Place {
            path: root.location(StandardPaths.DownloadLocation)
            icon: "file_download"
            label: qsTr("Downloads")
        }

        Place {
            path: root.location(StandardPaths.MusicLocation)
            icon: "music_note"
            label: qsTr("Music")
        }

        Place {
            path: root.location(StandardPaths.PicturesLocation)
            icon: "image"
            label: qsTr("Pictures")
        }

        Place {
            path: root.location(StandardPaths.MoviesLocation)
            icon: "video_library"
            label: qsTr("Videos")
        }
    }

    component Place: StyledRect {
        id: place

        required property string path
        required property string icon
        required property string label
        readonly property bool selected: path === root.dState.cwdPath

        Layout.fillWidth: true
        implicitHeight: placeInner.implicitHeight + Tokens.padding.medium * 2

        radius: Tokens.rounding.full
        color: Qt.alpha(Colours.palette.m3secondaryContainer, selected ? 1 : 0)

        StateLayer {
            color: place.selected ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurface
            onClicked: root.dState.cdToPath(place.path)
        }

        RowLayout {
            id: placeInner

            anchors.fill: parent
            anchors.margins: Tokens.padding.medium
            anchors.leftMargin: Tokens.padding.large
            anchors.rightMargin: Tokens.padding.large

            spacing: Tokens.spacing.medium

            MaterialIcon {
                text: place.icon
                color: place.selected ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurfaceVariant
                fontStyle: Tokens.font.icon.medium
                fill: place.selected ? 1 : 0

                Behavior on fill {
                    Anim {
                        type: Anim.DefaultEffects
                    }
                }
            }

            StyledText {
                Layout.fillWidth: true
                text: place.label
                color: place.selected ? Colours.palette.m3onSecondaryContainer : Colours.palette.m3onSurface
                font: Tokens.font.body.small
                elide: Text.ElideRight
            }
        }
    }
}
