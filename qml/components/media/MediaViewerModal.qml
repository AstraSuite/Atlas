import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../"
import "../controls"
import atlas

MouseArea {
    id: root

    property bool expanded: false
    onExpandedChanged: {
        if (!expanded && typeof splitContainer !== "undefined" && splitContainer) {
            splitContainer.focusActiveView();
        }
    }
    property string currentFilePath: ""
    property var mediaList: []
    property int currentIndex: -1
    property bool showControls: true
    property bool showFilmstrip: false

    readonly property var currentMediaItem: (currentIndex >= 0 && currentIndex < mediaList.length) ? mediaList[currentIndex] : null
    readonly property bool isImage: currentMediaItem ? (currentMediaItem.isImage || FileUtils.isImage(currentFilePath)) : false
    readonly property bool isVideo: currentMediaItem ? (currentMediaItem.isVideo || FileUtils.isVideo(currentFilePath)) : false

    // Null-safe handle to the lazily created video player
    readonly property alias videoPlayer: videoPlayerLoader.item

    function openFile(filePath, directoryModel) {
        if (!filePath || (!FileUtils.isImage(filePath) && !FileUtils.isVideo(filePath))) {
            return;
        }
        currentFilePath = filePath;
        let list = [];
        let curIdx = -1;

        if (directoryModel) {
            for (let i = 0; i < directoryModel.count; ++i) {
                let item = directoryModel.get(i);
                if (item && !item.isDir && (item.isImage || item.isVideo)) {
                    list.push(item);
                    if (item.path === filePath) {
                        curIdx = list.length - 1;
                    }
                }
            }
        }

        if (list.length === 0) {
            list = [{
                name: FileUtils.baseName(filePath),
                path: filePath,
                isImage: FileUtils.isImage(filePath),
                isVideo: FileUtils.isVideo(filePath)
            }];
            curIdx = 0;
        }

        mediaList = list;
        currentIndex = curIdx >= 0 ? curIdx : 0;
        expanded = true;
        activityTimer.restart();
    }

    function showNext() {
        if (mediaList.length > 1) {
            currentIndex = (currentIndex + 1) % mediaList.length;
            currentFilePath = mediaList[currentIndex].path;
            activityTimer.restart();
        }
    }

    function showPrevious() {
        if (mediaList.length > 1) {
            currentIndex = (currentIndex - 1 + mediaList.length) % mediaList.length;
            currentFilePath = mediaList[currentIndex].path;
            activityTimer.restart();
        }
    }

    function formatTime(ms) {
        if (!ms || isNaN(ms)) return "00:00";
        let totalSec = Math.floor(ms / 1000);
        let min = Math.floor(totalSec / 60);
        let sec = totalSec % 60;
        let hr = Math.floor(min / 60);
        min = min % 60;
        let secStr = sec < 10 ? "0" + sec : "" + sec;
        let minStr = min < 10 ? "0" + min : "" + min;
        if (hr > 0) {
            return `${hr}:${minStr}:${secStr}`;
        }
        return `${minStr}:${secStr}`;
    }

    anchors.fill: parent
    visible: opacity > 0.001
    enabled: expanded
    hoverEnabled: expanded
    z: 200

    opacity: expanded ? 1.0 : 0.0
    Behavior on opacity { Anim { type: Anim.FastEffects } }

    onClicked: activityTimer.restart()
    onWheel: wheel => wheel.accepted = true
    onPositionChanged: {
        showControls = true;
        activityTimer.restart();
    }

    Timer {
        id: activityTimer
        interval: 3000
        running: root.expanded && root.showControls && !controlHover.containsMouse
        onTriggered: {
            if (root.isVideo && videoPlayer && videoPlayer.isPlaying) {
                root.showControls = false;
            }
        }
    }

    // Scrim / Backdrop Background
    Rectangle {
        anchors.fill: parent
        color: Colours.palette.m3scrim
        opacity: 0.94
    }

    // Main Content Area
    Item {
        anchors.fill: parent

        // Image Viewer Canvas
        ImageViewer {
            id: imageViewer
            anchors.fill: parent
            source: root.isImage ? Qt.resolvedUrl("file://" + root.currentFilePath) : ""
            visible: root.isImage
            onToggleControlsRequested: root.showControls = !root.showControls
        }

        // Video Player Canvas - Created lazily so Qt Multimedia only initializes when opened
        Loader {
            id: videoPlayerLoader
            anchors.fill: parent
            active: root.expanded

            sourceComponent: VideoPlayer {
                anchors.fill: parent
                source: root.isVideo ? Qt.resolvedUrl("file://" + root.currentFilePath) : ""
                filePath: root.currentFilePath
                visible: root.isVideo
                onToggleControlsRequested: root.showControls = !root.showControls
            }
        }
    }

    // Navigation Arrow Buttons
    IconButton {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: Tokens.padding.medium
        visible: root.mediaList.length > 1 && root.showControls
        opacity: root.showControls ? 1.0 : 0.0
        Behavior on opacity { Anim { type: Anim.FastEffects } }

        type: IconButton.Tonal
        isRound: true
        padding: Tokens.padding.medium
        icon: "chevron_left"
        onClicked: root.showPrevious()
    }

    IconButton {
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.rightMargin: Tokens.padding.medium
        visible: root.mediaList.length > 1 && root.showControls
        opacity: root.showControls ? 1.0 : 0.0
        Behavior on opacity { Anim { type: Anim.FastEffects } }

        type: IconButton.Tonal
        isRound: true
        padding: Tokens.padding.medium
        icon: "chevron_right"
        onClicked: root.showNext()
    }

    // Top Header Bar
    StyledRect {
        id: topBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        implicitHeight: 56
        color: Qt.alpha(Colours.palette.m3surfaceContainerHighest, 0.75)
        opacity: root.showControls ? 1.0 : 0.0
        Behavior on opacity { Anim { type: Anim.FastEffects } }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: Tokens.padding.medium
            anchors.rightMargin: Tokens.padding.medium
            spacing: Tokens.spacing.medium

            IconButton {
                id: closeHover

                implicitWidth: 36
                implicitHeight: 36
                type: IconButton.Text
                isRound: true
                icon: "arrow_back"
                font: Tokens.font.icon.medium
                onClicked: root.expanded = false
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                StyledText {
                    text: root.currentMediaItem ? root.currentMediaItem.name : FileUtils.baseName(root.currentFilePath)
                    color: Colours.palette.m3onSurface
                    font: Tokens.font.body.builders.medium.weight(Font.Bold).build()
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                StyledText {
                    text: `${root.currentIndex + 1} of ${root.mediaList.length}`
                    color: Colours.palette.m3onSurfaceVariant
                    font: Tokens.font.label.small
                    visible: root.mediaList.length > 1
                }
            }

            // Image specific actions
            RowLayout {
                visible: root.isImage
                spacing: Tokens.spacing.extraSmall

                IconButton {
                    id: zoomInHover

                    implicitWidth: 36
                    implicitHeight: 36
                    type: IconButton.Text
                    isRound: true
                    icon: "zoom_in"
                    font: Tokens.font.icon.small
                    onClicked: imageViewer.zoomIn()
                }

                IconButton {
                    id: zoomOutHover

                    implicitWidth: 36
                    implicitHeight: 36
                    type: IconButton.Text
                    isRound: true
                    icon: "zoom_out"
                    font: Tokens.font.icon.small
                    onClicked: imageViewer.zoomOut()
                }

                IconButton {
                    id: resetZoomHover

                    implicitWidth: 36
                    implicitHeight: 36
                    type: IconButton.Text
                    isRound: true
                    icon: "aspect_ratio"
                    font: Tokens.font.icon.small
                    onClicked: imageViewer.resetZoom()
                }

                IconButton {
                    id: rotateHover

                    implicitWidth: 36
                    implicitHeight: 36
                    type: IconButton.Text
                    isRound: true
                    icon: "rotate_right"
                    font: Tokens.font.icon.small
                    onClicked: imageViewer.rotateClockwise()
                }
            }

            // Open In Default External App
            IconButton {
                id: extHover

                implicitWidth: 36
                implicitHeight: 36
                type: IconButton.Text
                isRound: true
                icon: "open_in_new"
                font: Tokens.font.icon.small
                onClicked: AppIntegration.openWithDefault(root.currentFilePath)
            }

            // Fullscreen Toggle
            IconButton {
                id: fsHover

                implicitWidth: 36
                implicitHeight: 36
                type: IconButton.Text
                isRound: true
                icon: window.visibility === Window.FullScreen ? "fullscreen_exit" : "fullscreen"
                font: Tokens.font.icon.small
                onClicked: {
                        window.visibility = (window.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen);
                    }
            }
        }
    }

    // Bottom Floating Control Bar
    StyledRect {
        id: bottomControls
        anchors.bottom: parent.bottom
        anchors.bottomMargin: Tokens.padding.medium + (filmstrip.visible ? (filmstrip.height + Tokens.padding.small) : 0)
        anchors.horizontalCenter: parent.horizontalCenter
        implicitWidth: root.isVideo ? Math.min(parent.width - 40, 560) : 48
        implicitHeight: 48
        radius: Tokens.rounding.full
        color: Qt.alpha(Colours.palette.m3surfaceContainerHighest, 0.85)
        visible: (root.isVideo || root.mediaList.length > 1)
        opacity: root.showControls ? 1.0 : 0.0
        Behavior on opacity { Anim { type: Anim.FastEffects } }
        Behavior on implicitWidth { Anim { type: Anim.FastSpatial } }
        Behavior on anchors.bottomMargin { Anim { type: Anim.FastSpatial } }

        MouseArea {
            id: controlHover
            anchors.fill: parent
            hoverEnabled: true
            onEntered: activityTimer.stop()
            onExited: activityTimer.restart()
        }

        // Full Playback Row
        RowLayout {
            id: controlsRow
            visible: root.isVideo
            anchors.fill: parent
            anchors.leftMargin: Tokens.padding.medium
            anchors.rightMargin: Tokens.padding.medium
            spacing: Tokens.spacing.small

            // Play / Pause
            IconButton {
                type: IconButton.Filled
                isRound: true
                shapeMorph: true
                icon: videoPlayer && videoPlayer.isPlaying ? "pause" : "play_arrow"
                onClicked: if (videoPlayer) videoPlayer.togglePlay()
            }

            // Video Seek Bar & Timestamps
            RowLayout {
                Layout.fillWidth: true
                spacing: Tokens.spacing.small

                StyledText {
                    text: root.formatTime(videoPlayer ? videoPlayer.position : 0)
                    font: Tokens.font.mono.small
                    color: Colours.palette.m3onSurface
                    Layout.preferredWidth: 44
                    horizontalAlignment: Text.AlignRight
                }

                StyledSlider {
                    id: videoSlider
                    Layout.fillWidth: true
                    implicitHeight: 8
                    from: 0
                    to: videoPlayer ? Math.max(1, videoPlayer.duration) : 1
                    value: videoPlayer ? videoPlayer.position : 0

                    onInteraction: v => {
                        if (videoPlayer) videoPlayer.seek(v);
                    }
                }

                StyledText {
                    text: root.formatTime(videoPlayer ? videoPlayer.duration : 0)
                    font: Tokens.font.mono.small
                    color: Colours.palette.m3onSurfaceVariant
                    Layout.preferredWidth: 44
                    horizontalAlignment: Text.AlignLeft
                }
            }

            // Volume Controls
            RowLayout {
                spacing: 4

                IconButton {
                    type: IconButton.Text
                    isRound: true
                    font: Tokens.font.icon.small
                    icon: videoPlayer ? (videoPlayer.muted || videoPlayer.volume === 0 ? "volume_off" : (videoPlayer.volume > 0.5 ? "volume_up" : "volume_down")) : "volume_up"
                    onClicked: if (videoPlayer) videoPlayer.muted = !videoPlayer.muted
                }

                StyledSlider {
                    implicitWidth: 60
                    implicitHeight: 6
                    from: 0.0
                    to: 1.0
                    value: videoPlayer ? videoPlayer.volume : 1.0
                    onInteraction: v => {
                        if (videoPlayer) {
                            videoPlayer.volume = v;
                            videoPlayer.muted = false;
                        }
                    }
                }
            }

            // Loop Toggle
            IconButton {
                type: IconButton.Tonal
                isRound: true
                font: Tokens.font.icon.small
                icon: "repeat"
                internalChecked: videoPlayer ? videoPlayer.loop : false
                onClicked: if (videoPlayer) videoPlayer.loop = !videoPlayer.loop
            }

            // Filmstrip Toggle
            IconButton {
                visible: root.mediaList.length > 1
                type: IconButton.Tonal
                isRound: true
                font: Tokens.font.icon.small
                icon: "photo_library"
                internalChecked: root.showFilmstrip
                onClicked: root.showFilmstrip = !root.showFilmstrip
            }
        }

        // Single Centered Gallery Button
        IconButton {
            anchors.centerIn: parent
            visible: !root.isVideo && root.mediaList.length > 1
            type: IconButton.Tonal
            isRound: true
            font: Tokens.font.icon.small
            icon: "photo_library"
            internalChecked: root.showFilmstrip
            onClicked: root.showFilmstrip = !root.showFilmstrip
        }
    }

    // Bottom Filmstrip Carousel
    MediaFilmstrip {
        id: filmstrip
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Tokens.padding.medium
        mediaList: root.mediaList
        currentIndex: root.currentIndex
        active: root.showFilmstrip && root.mediaList.length > 1
        showControls: root.showControls
        onItemSelected: idx => {
            root.currentIndex = idx;
            root.currentFilePath = root.mediaList[idx].path;
            activityTimer.restart();
        }
    }

    // Keyboard Shortcuts inside Media Viewer
    Shortcut {
        enabled: root.expanded
        sequence: "Space"
        onActivated: {
            if (root.isVideo) {
                if (videoPlayer) videoPlayer.togglePlay();
            } else {
                root.expanded = false;
            }
        }
    }

    Shortcut {
        enabled: root.expanded
        sequence: "Left"
        onActivated: root.showPrevious()
    }

    Shortcut {
        enabled: root.expanded
        sequence: "Right"
        onActivated: root.showNext()
    }

    Shortcut {
        enabled: root.expanded
        sequence: "Escape"
        onActivated: root.expanded = false
    }

    Shortcut {
        enabled: root.expanded
        sequence: "R"
        onActivated: {
            if (root.isImage) imageViewer.rotateClockwise();
        }
    }

    Shortcut {
        enabled: root.expanded
        sequence: "F"
        onActivated: window.visibility = (window.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen)
    }
}
