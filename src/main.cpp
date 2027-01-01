#include "app/cli.hpp"
#include "providers/iconprovider.hpp"
#include "providers/thumbnailprovider.hpp"
#include "services/promptservice.hpp"
#include "util/qthelpers.hpp"
#include "services/embeddedterminal.hpp"
#include "util/stderrfilter.hpp"

#include <QApplication>
#include <QtQml/qqmlextensionplugin.h>
#include <QQmlApplicationEngine>
#include <QUrl>

// The vendored M3Shapes, linked in statically (import AtlasShapes).
Q_IMPORT_QML_PLUGIN(AtlasShapesPlugin)

int main(int argc, char** argv) {
    const QString version = QStringLiteral(ATLAS_VERSION);
    atlas::cli::parse(argc, argv, version);
    atlas::stderrfilter::install();
    atlas::EmbeddedTerminal::setupEnvironment();
    atlas::native::preApplicationSetup();

    // A QApplication rather than a QGuiApplication: KIO's widget-side jobs
    // (service menus, open-with, error dialogs) need one. The UI is QML.
    QApplication app(argc, argv);
    atlas::native::setupApplication(version);
    // KIO's questions (conflicts, host keys, SSL) in Atlas's QML, not widgets.
    atlas::installKioPrompts();

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icon"), new atlas::core::IconImageProvider());
    engine.addImageProvider(QStringLiteral("thumb"), new atlas::core::ThumbnailImageProvider());
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/atlas/qml/main.qml")));

    return app.exec();
}
