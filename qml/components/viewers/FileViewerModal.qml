// Atlas's embedded viewers in one dialog: a text editor, a PDF viewer and
// an archive browser, picked by FileViewers.kindFor().

import QtQuick
import QtQuick.Layouts
import "../"
import "../controls"
import atlas

MouseArea {
    id: root

    property bool expanded: false
    property string filePath
    property string kind
    // Asked before closing over unsaved text.
    property bool confirmingClose: false

    readonly property var page: content.item ? content.item.page : null

    signal showFolderRequested(string path)

    // Opens path in the viewer that fits it; false when none does.
    function openFile(path: string): bool {
        const k = FileViewers.kindFor(path);
        if (k.length === 0)
            return false;
        confirmingClose = false;
        kind = k;
        filePath = path;
        expanded = true;
        return true;
    }

    function requestClose(): void {
        if (page && page.modified) {
            confirmingClose = true;
            return;
        }
        close();
    }

    function close(): void {
        confirmingClose = false;
        expanded = false;
    }

    anchors.fill: parent
    visible: opacity > 0.001
    enabled: expanded
    hoverEnabled: expanded
    cursorShape: expanded ? Qt.ArrowCursor : undefined
    z: 110

    opacity: expanded ? 1.0 : 0.0
    Behavior on opacity {
        Anim {
            type: Anim.FastEffects
        }
    }

    onExpandedChanged: {
        if (expanded)
            Qt.callLater(() => page && page.focusEditor());
        else if (typeof splitContainer !== "undefined" && splitContainer)
            splitContainer.focusActiveView();
    }
    onClicked: root.requestClose()
    onWheel: wheel => wheel.accepted = true
    Keys.onEscapePressed: root.requestClose()

    Rectangle {
        anchors.fill: parent
        color: Qt.alpha(Colours.palette.m3scrim, 0.45)
    }

    LazyContent {
        id: content

        expanded: root.expanded
        sourceComponent: Item {
            id: body

            readonly property alias page: pageLoader.item

            // The PDF view loads by URL: QtPdf is optional, and a missing
            // module then only breaks that view, not this dialog.
            function loadPage(): void {
                if (root.kind === "pdf") {
                    pageLoader.sourceComponent = null;
                    pageLoader.setSource(Qt.resolvedUrl("PdfViewerView.qml"), { path: root.filePath });
                } else {
                    pageLoader.source = "";
                    pageLoader.sourceComponent = root.kind === "text" ? textPage : root.kind === "archive" ? archivePage : null;
                }
            }

            Component.onCompleted: loadPage()

            Connections {
                target: root

                function onFilePathChanged() {
                    body.loadPage();
                }
                function onKindChanged() {
                    body.loadPage();
                }
            }

            StyledRect {
                id: card

                anchors.centerIn: parent
                width: Math.min(parent.width - 64, 1200)
                height: Math.min(parent.height - 64, 860)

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
                    anchors.margins: Tokens.padding.large
                    spacing: Tokens.spacing.medium

                    // Header: the file, and ways out.
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Tokens.spacing.medium

                        CachingIconImage {
                            implicitSize: 32
                            source: FileUtils.iconForFile(FileUtils.baseName(root.filePath), false, FileUtils.mimeTypeForFile(root.filePath))
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0

                            StyledText {
                                Layout.fillWidth: true
                                text: FileUtils.baseName(root.filePath)
                                color: Colours.palette.m3onSurface
                                font: Tokens.font.body.builders.large.weight(Font.Bold).build()
                                elide: Text.ElideMiddle
                            }

                            StyledText {
                                Layout.fillWidth: true
                                text: FileUtils.shortenHome(root.filePath.substring(0, root.filePath.lastIndexOf("/")) || "/")
                                color: Colours.palette.m3outline
                                font: Tokens.font.label.medium
                                elide: Text.ElideMiddle
                            }
                        }

                        IconButton {
                            type: IconButton.Text
                            icon: "open_in_new"
                            onClicked: {
                                AppIntegration.openWithDefault(root.filePath);
                                root.requestClose();
                            }

                            StyledToolTip {
                                text: qsTr("Open in its app")
                                visible: parent.hovered
                            }
                        }

                        IconButton {
                            type: IconButton.Text
                            icon: "close"
                            onClicked: root.requestClose()
                        }
                    }

                    Loader {
                        id: pageLoader

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                    }

                    // Unsaved text: save, drop it, or keep editing.
                    StyledRect {
                        Layout.fillWidth: true
                        visible: root.confirmingClose
                        implicitHeight: confirmRow.implicitHeight + Tokens.padding.medium * 2
                        radius: Tokens.rounding.large
                        color: Colours.palette.m3secondaryContainer

                        RowLayout {
                            id: confirmRow

                            anchors.fill: parent
                            anchors.margins: Tokens.padding.medium
                            anchors.leftMargin: Tokens.padding.large
                            spacing: Tokens.spacing.small

                            StyledText {
                                Layout.fillWidth: true
                                text: qsTr("Save your changes before closing?")
                                color: Colours.palette.m3onSecondaryContainer
                            }

                            TextButton {
                                type: ButtonBase.Text
                                text: qsTr("Keep Editing")
                                onClicked: {
                                    root.confirmingClose = false;
                                    root.page.focusEditor();
                                }
                            }

                            TextButton {
                                type: ButtonBase.Tonal
                                text: qsTr("Discard")
                                onClicked: root.close()
                            }

                            TextButton {
                                type: ButtonBase.Filled
                                text: qsTr("Save")
                                onClicked: {
                                    if (root.page.save())
                                        root.close();
                                    else
                                        root.confirmingClose = false;
                                }
                            }
                        }
                    }
                }
            }

            Component {
                id: textPage

                TextEditorView {
                    path: root.filePath
                }
            }

            Component {
                id: archivePage

                ArchiveViewerView {
                    path: root.filePath
                    onShowFolderRequested: folder => {
                        root.close();
                        root.showFolderRequested(folder);
                    }
                }
            }
        }
    }
}
