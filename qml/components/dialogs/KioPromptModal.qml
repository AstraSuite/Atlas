pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import "../"
import "../controls"
import atlas

// Atlas's answer to KIO's widget dialogs: file conflicts, skip-on-error,
// worker message boxes (such as trusting an SFTP host key) and SSL
// warnings, one at a time from PromptService.
MouseArea {
    id: root

    readonly property var request: PromptService.current
    readonly property bool richText: kind !== "conflict" && /^\s*<(html|qt)>/i.test(request.text ?? "")
    readonly property string kind: request.kind ?? ""
    readonly property bool expanded: PromptService.active
    property bool applyToAll: false

    anchors.fill: parent
    visible: opacity > 0.001
    enabled: expanded
    hoverEnabled: expanded
    z: 150

    opacity: expanded ? 1 : 0
    Behavior on opacity {
        Anim {
            type: Anim.FastEffects
        }
    }

    onWheel: wheel => wheel.accepted = true
    onRequestChanged: {
        applyToAll = false;
        if (expanded)
            forceActiveFocus();
    }
    onExpandedChanged: {
        if (!expanded && typeof splitContainer !== "undefined" && splitContainer)
            splitContainer.focusActiveView();
    }

    // The answer that closes the prompt without choosing (Escape).
    function dismiss(): void {
        if (kind === "conflict" || kind === "skip")
            PromptService.respond(PromptService.Cancel);
        else if (kind === "ssl")
            PromptService.respond(PromptService.SslReject);
        else if (kind === "message")
            PromptService.respond(request.hasCancel ? PromptService.MessageCancel : request.secondary ? PromptService.MessageSecondary : PromptService.MessageOk);
    }

    // Conflict and skip answers, widened to "all" when the box is ticked.
    function answer(action: int, text: string): void {
        if (applyToAll) {
            const all = {
                [PromptService.Overwrite]: PromptService.OverwriteAll,
                [PromptService.Skip]: PromptService.SkipAll,
                [PromptService.Rename]: PromptService.RenameAll,
                [PromptService.Resume]: PromptService.ResumeAll,
                [PromptService.ReplaceInvalidChars]: PromptService.ReplaceAllInvalidChars
            };
            if (all[action] !== undefined)
                action = all[action];
        }
        PromptService.respond(action, text ?? "");
    }

    Keys.onEscapePressed: dismiss()

    Rectangle {
        anchors.fill: parent
        color: Qt.alpha(Colours.palette.m3scrim, 0.4)
    }

    StyledRect {
        id: card

        anchors.centerIn: parent
        width: Math.min(parent.width - 48, root.kind === "conflict" ? 560 : 460)
        height: Math.min(parent.height - 32, col.implicitHeight + Tokens.padding.large * 2)

        radius: Tokens.rounding.large
        ttyFrame: true
        color: Colours.palette.m3surfaceContainerHigh
        clip: true

        scale: root.expanded ? 1 : 0.94
        Behavior on scale {
            Anim {
                type: Anim.FastEffects
                easing: Tokens.anim.standard
            }
        }

        MouseArea {
            anchors.fill: parent
            onClicked: mouse => mouse.accepted = true
        }

        ColumnLayout {
            id: col

            anchors.fill: parent
            anchors.margins: Tokens.padding.large
            spacing: Tokens.spacing.medium

            RowLayout {
                Layout.fillWidth: true
                spacing: Tokens.spacing.small

                MaterialIcon {
                    text: {
                        switch (root.kind) {
                        case "conflict":
                            return "file_copy";
                        case "skip":
                            return "error";
                        case "ssl":
                            return "gpp_maybe";
                        }
                        switch (root.request.level) {
                        case "error":
                            return "error";
                        case "warning":
                            return "warning";
                        case "info":
                            return "info";
                        }
                        return "help";
                    }
                    color: root.kind === "skip" || root.kind === "ssl" || root.request.level === "error" || root.request.level === "warning"
                        ? Colours.palette.m3error : Colours.palette.m3primary
                    fontStyle: Tokens.font.icon.medium
                }

                StyledText {
                    Layout.fillWidth: true
                    text: {
                        if (root.kind === "conflict")
                            return root.request.sourceIsDir && root.request.destinationIsDir ? qsTr("Folder already exists") : qsTr("File already exists");
                        if (root.kind === "skip")
                            return qsTr("Something went wrong");
                        return root.request.title || qsTr("Atlas");
                    }
                    color: Colours.palette.m3onSurface
                    font: Tokens.font.title.medium
                    elide: Text.ElideRight
                }

                StyledText {
                    visible: PromptService.pending > 1
                    text: qsTr("%1 waiting").arg(PromptService.pending - 1)
                    color: Colours.palette.m3onSurfaceVariant
                    font: Tokens.font.label.medium
                }
            }

            StyledText {
                Layout.fillWidth: true
                text: root.kind === "conflict"
                    ? (root.request.overwriteItself
                        ? qsTr("\"%1\" cannot be copied onto itself.").arg(root.request.name)
                        : qsTr("\"%1\" already exists in %2.").arg(root.request.name).arg(root.request.destinationDir))
                    : root.richText ? (root.request.text ?? "").replace(/<pre>([\s\S]*?)<\/pre>/gi, "<p><tt>$1</tt></p>") : (root.request.text ?? "")
                color: Colours.palette.m3onSurfaceVariant
                font: Tokens.font.body.medium
                // Some workers (sftp's host check) send HTML, with keys in
                // <pre>, which never wraps; names in conflicts stay plain.
                wrapMode: root.richText ? Text.WrapAtWordBoundaryOrAnywhere : Text.Wrap
                textFormat: root.richText ? Text.RichText : Text.PlainText
            }

            // Side by side: the file being copied and the one in the way.
            RowLayout {
                Layout.fillWidth: true
                visible: root.kind === "conflict" && !root.request.overwriteItself
                spacing: Tokens.spacing.small

                Repeater {
                    model: [
                        {
                            label: qsTr("Incoming"),
                            path: root.request.source ?? "",
                            size: root.request.sourceSize ?? "",
                            modified: root.request.sourceModified ?? "",
                            newer: !!root.request.sourceNewer
                        },
                        {
                            label: qsTr("Existing"),
                            path: root.request.destination ?? "",
                            size: root.request.destinationSize ?? "",
                            modified: root.request.destinationModified ?? "",
                            newer: !root.request.sourceNewer && !!root.request.sourceModified
                        }
                    ]

                    StyledRect {
                        id: side

                        required property var modelData

                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        implicitHeight: sideCol.implicitHeight + Tokens.padding.medium * 2
                        radius: Tokens.rounding.medium
                        ttyFrame: true
                        color: Colours.tPalette.m3surfaceContainerHighest

                        ColumnLayout {
                            id: sideCol

                            anchors.fill: parent
                            anchors.margins: Tokens.padding.medium
                            spacing: Tokens.spacing.extraSmall

                            RowLayout {
                                Layout.fillWidth: true

                                StyledText {
                                    Layout.fillWidth: true
                                    text: side.modelData.label
                                    color: Colours.palette.m3primary
                                    font: Tokens.font.label.large
                                }

                                StyledText {
                                    visible: side.modelData.newer
                                    text: qsTr("Newer")
                                    color: Colours.palette.m3tertiary
                                    font: Tokens.font.label.small
                                }
                            }

                            StyledText {
                                Layout.fillWidth: true
                                text: side.modelData.path
                                color: Colours.palette.m3onSurface
                                font: Tokens.font.body.small
                                elide: Text.ElideMiddle
                            }

                            StyledText {
                                Layout.fillWidth: true
                                text: [side.modelData.size, side.modelData.modified].filter(s => s).join(" • ")
                                visible: text.length > 0
                                color: Colours.palette.m3onSurfaceVariant
                                font: Tokens.font.body.small
                            }
                        }
                    }
                }
            }

            StyledTextField {
                id: newName

                Layout.fillWidth: true
                visible: root.kind === "conflict" && !!root.request.canRename && !root.applyToAll
                supportingText: qsTr("New name")
                text: root.request.suggestedName ?? ""
                onAccepted: if (text && text !== root.request.name) root.answer(PromptService.Rename, text)
            }

            StyledText {
                Layout.fillWidth: true
                visible: !!root.request.details
                text: root.request.details ?? ""
                color: Colours.palette.m3onSurfaceVariant
                font: Tokens.font.body.small
                wrapMode: Text.WrapAnywhere
                textFormat: Text.PlainText
                maximumLineCount: 8
                elide: Text.ElideRight
            }

            StyledCheckBox {
                visible: (root.kind === "conflict" || root.kind === "skip") && !!root.request.multiple
                checked: root.applyToAll
                text: qsTr("Do this for all remaining conflicts")
                onCheckedChanged: root.applyToAll = checked
            }

            Flow {
                Layout.fillWidth: true
                layoutDirection: Qt.RightToLeft
                spacing: Tokens.spacing.small

                // Conflict
                TextButton {
                    visible: root.kind === "conflict" && !!root.request.canRename
                    type: ButtonBase.Filled
                    text: root.applyToAll ? qsTr("Keep both") : qsTr("Rename")
                    enabled: root.applyToAll || (newName.text.length > 0 && newName.text !== root.request.name)
                    onClicked: root.answer(PromptService.Rename, newName.text)
                }
                TextButton {
                    visible: root.kind === "conflict" && !!root.request.canOverwrite
                    type: ButtonBase.Tonal
                    text: qsTr("Replace")
                    onClicked: root.answer(PromptService.Overwrite, "")
                }
                TextButton {
                    visible: root.kind === "conflict" && !!root.request.canOverwrite && !!root.request.multiple && root.applyToAll
                    type: ButtonBase.Tonal
                    text: qsTr("Replace older")
                    onClicked: PromptService.respond(PromptService.OverwriteWhenOlder)
                }
                TextButton {
                    visible: root.kind === "conflict" && !!root.request.canResume
                    type: ButtonBase.Tonal
                    text: qsTr("Resume")
                    onClicked: root.answer(PromptService.Resume, "")
                }

                // Skip
                TextButton {
                    visible: root.kind === "skip" && !!root.request.canRetry
                    type: ButtonBase.Filled
                    text: qsTr("Retry")
                    onClicked: PromptService.respond(PromptService.Retry)
                }
                TextButton {
                    visible: root.kind === "skip" && !!root.request.canReplaceChars
                    type: ButtonBase.Tonal
                    text: qsTr("Replace characters")
                    onClicked: root.answer(PromptService.ReplaceInvalidChars, "")
                }

                TextButton {
                    visible: (root.kind === "conflict" && !!root.request.canSkip) || root.kind === "skip"
                    type: ButtonBase.Tonal
                    text: qsTr("Skip")
                    onClicked: root.answer(PromptService.Skip, "")
                }

                // Message box
                TextButton {
                    visible: root.kind === "message" && !!root.request.primary
                    type: ButtonBase.Filled
                    text: root.request.primary ?? ""
                    onClicked: PromptService.respond(root.request.continueCancel ? PromptService.MessageContinue : PromptService.MessagePrimary)
                }
                TextButton {
                    visible: root.kind === "message" && !!root.request.secondary
                    type: ButtonBase.Tonal
                    text: root.request.secondary ?? ""
                    onClicked: PromptService.respond(PromptService.MessageSecondary)
                }
                TextButton {
                    visible: root.kind === "message" && !root.request.primary && !root.request.secondary
                    type: ButtonBase.Filled
                    text: qsTr("OK")
                    onClicked: PromptService.respond(PromptService.MessageOk)
                }

                // SSL
                TextButton {
                    visible: root.kind === "ssl"
                    type: ButtonBase.Tonal
                    text: qsTr("Connect anyway")
                    onClicked: PromptService.respond(PromptService.SslIgnore)
                }
                TextButton {
                    visible: root.kind === "ssl"
                    type: ButtonBase.Filled
                    text: qsTr("Don't connect")
                    onClicked: PromptService.respond(PromptService.SslReject)
                }

                TextButton {
                    visible: root.kind === "conflict" || root.kind === "skip" || (root.kind === "message" && !!root.request.hasCancel)
                    type: ButtonBase.Text
                    text: root.kind === "message" ? qsTr("Cancel") : qsTr("Stop")
                    onClicked: root.dismiss()
                }
            }
        }
    }
}
