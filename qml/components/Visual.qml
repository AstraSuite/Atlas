import QtQuick
import atlas

// A file's picture: its thumbnail (image://thumb) when there is one, else
// `fallbackSource` (usually the theme icon), loaded asynchronously at the
// size it is shown. Stands in for caelestia-shell's C++ Visual item, with
// the same `source`, `fillMode` and `ready` surface.
Item {
    id: root

    property url source
    property url fallbackSource
    property int fillMode: Image.PreserveAspectFit
    readonly property bool ready: image.status === Image.Ready
    readonly property bool showingFallback: image.source.toString() !== "" && image.source === root.fallbackSource
    readonly property alias paintedWidth: image.paintedWidth
    readonly property alias paintedHeight: image.paintedHeight

    Image {
        id: image

        anchors.fill: parent
        asynchronous: true
        cache: true
        smooth: true
        mipmap: true
        fillMode: root.fillMode
        sourceSize: Qt.size(Math.ceil(root.width * Screen.devicePixelRatio), Math.ceil(root.height * Screen.devicePixelRatio))
        source: root.source.toString() !== "" ? root.source : root.fallbackSource

        onStatusChanged: {
            // No thumbnailer could handle it: show the icon instead.
            if (status === Image.Error && source !== root.fallbackSource && root.fallbackSource.toString() !== "")
                source = root.fallbackSource;
        }
    }

    onSourceChanged: image.source = root.source.toString() !== "" ? root.source : root.fallbackSource
}
