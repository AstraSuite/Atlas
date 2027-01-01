// A PDF viewer for the embedded viewer, on QtPdf's multi-page view.

import QtQuick
import QtQuick.Layouts
import QtQuick.Pdf
import "../"
import "../controls"
import atlas

ColumnLayout {
    id: root

    property string path
    readonly property bool modified: false

    function focusEditor(): void {
        pages.forceActiveFocus();
    }

    spacing: Tokens.spacing.small

    PdfDocument {
        id: doc

        source: root.path.length > 0 ? "file://" + root.path : ""
        onStatusChanged: {
            // Fit the width once the first page is known.
            if (doc.status === PdfDocument.Ready)
                Qt.callLater(() => pages.scaleToWidth(pageArea.width - Tokens.padding.large * 2, pageArea.height));
        }
    }

    // Toolbar
    RowLayout {
        Layout.fillWidth: true
        spacing: Tokens.spacing.small

        IconButton {
            type: IconButton.Tonal
            icon: "keyboard_arrow_up"
            disabled: pages.currentPage <= 0
            onClicked: pages.goToPage(pages.currentPage - 1)
        }

        IconButton {
            type: IconButton.Tonal
            icon: "keyboard_arrow_down"
            disabled: pages.currentPage >= doc.pageCount - 1
            onClicked: pages.goToPage(pages.currentPage + 1)
        }

        StyledText {
            Layout.fillWidth: true
            Layout.leftMargin: Tokens.spacing.small
            text: doc.status === PdfDocument.Ready ? qsTr("Page %1 of %2").arg(pages.currentPage + 1).arg(doc.pageCount) : ""
            color: Colours.palette.m3outline
            font: Tokens.font.label.medium
        }

        IconButton {
            type: IconButton.Text
            icon: "zoom_out"
            onClicked: pages.renderScale = Math.max(0.2, pages.renderScale / 1.2)
        }

        StyledText {
            text: qsTr("%1%").arg(Math.round(pages.renderScale * 100))
            color: Colours.palette.m3onSurfaceVariant
            font: Tokens.font.label.medium
        }

        IconButton {
            type: IconButton.Text
            icon: "zoom_in"
            onClicked: pages.renderScale = Math.min(8, pages.renderScale * 1.2)
        }

        IconButton {
            type: IconButton.Tonal
            icon: "fit_width"
            onClicked: pages.scaleToWidth(pageArea.width - Tokens.padding.large * 2, pageArea.height)

            StyledToolTip {
                text: qsTr("Fit width")
                visible: parent.hovered
            }
        }

        IconButton {
            type: IconButton.Tonal
            icon: "fit_screen"
            onClicked: pages.scaleToPage(pageArea.width - Tokens.padding.large * 2, pageArea.height - Tokens.padding.large * 2)

            StyledToolTip {
                text: qsTr("Fit page")
                visible: parent.hovered
            }
        }
    }

    StyledRect {
        id: pageArea

        Layout.fillWidth: true
        Layout.fillHeight: true
        radius: Tokens.rounding.large
        color: Colours.tPalette.m3surfaceContainer
        clip: true

        StyledText {
            anchors.centerIn: parent
            visible: doc.status === PdfDocument.Error
            text: qsTr("The PDF could not be opened.")
            color: Colours.palette.m3error
        }

        PdfMultiPageView {
            id: pages

            anchors.fill: parent
            visible: doc.status === PdfDocument.Ready
            document: doc
        }
    }
}
