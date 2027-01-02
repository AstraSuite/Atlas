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
    // The picker gets its own app id, so compositor rules can float and size
    // it like a dialog without touching the file manager's windows.
    if (!atlas::cli::options().pickMode.isEmpty())
        QGuiApplication::setDesktopFileName(QStringLiteral("atlas-picker"));
    atlas::native::setupApplication(version);
    // KIO's questions (conflicts, host keys, SSL) in Atlas's QML, not widgets.
    atlas::installKioPrompts();

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icon"), new atlas::core::IconImageProvider());
    engine.addImageProvider(QStringLiteral("thumb"), new atlas::core::ThumbnailImageProvider());
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    // atlas --pick: the file chooser window instead of the file manager.
    engine.loadFromModule(QStringLiteral("atlas"), atlas::cli::options().pickMode.isEmpty() ? QStringLiteral("Main") : QStringLiteral("PickerWindow"));

    return app.exec();
}
