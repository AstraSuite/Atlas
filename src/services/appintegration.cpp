#include "appintegration.hpp"

#include "geometrydata.hpp"
#include "mimeservice.hpp"
#include "theme/papiruswatcher.hpp"
#include "util/paths.hpp"
#include "util/process.hpp"

#include <KApplicationTrader>
#include <KDesktopFile>
#include <KConfigGroup>
#include <KFileItemActions>
#include <KFileItemListProperties>
#include <KIO/OpenUrlJob>
#include <QMenu>
#include <functional>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QSet>

namespace atlas {

namespace {

bool has(const QString& program) {
    return !process::find(program).isEmpty();
}

QString scriptsFolder() {
    return paths::home() + QStringLiteral("/.local/share/atlas/scripts");
}

QString fileUrl(const QString& path) {
    return paths::toUrl(path).toString();
}

QString materialIconForCategories(const QStringList& categories) {
    static const QList<QPair<QStringList, QString>> table {
        { { "development", "ide" }, "code" },
        { { "audiovideo", "audio", "video" }, "music_note" },
        { { "graphics", "2dgraphics" }, "palette" },
        { { "office", "wordprocessor", "spreadsheet", "presentation" }, "description" },
        { { "education" }, "school" },
        { { "game" }, "sports_esports" },
        { { "network", "internet" }, "language" },
        { { "settings", "system" }, "settings" },
        { { "utility", "filetools" }, "build" },
        { { "accessibility" }, "accessibility_new" },
        { { "security" }, "security" },
        { { "science" }, "science" },
        { { "finance" }, "account_balance" },
        { { "hal", "coreutils" }, "terminal" },
    };
    for (const QString& category : categories) {
        const QString c = category.toLower();
        for (const auto& [names, icon] : table) {
            if (names.contains(c))
                return icon;
        }
    }
    return QStringLiteral("extension");
}

// XOR 0x5A keeps the easter eggs out of `strings`.
template <size_t N> QString decode(const unsigned char (&data)[N]) {
    QByteArray bytes(static_cast<qsizetype>(N), Qt::Uninitialized);
    for (size_t i = 0; i < N; ++i)
        bytes[static_cast<qsizetype>(i)] = static_cast<char>(data[i] ^ 0x5A);
    return QString::fromUtf8(bytes);
}

bool matchesXor(const QByteArray& raw, std::initializer_list<unsigned char> target) {
    if (raw.size() != static_cast<qsizetype>(target.size()))
        return false;
    qsizetype i = 0;
    for (unsigned char t : target) {
        if ((static_cast<unsigned char>(raw[i++]) ^ 0x5A) != t)
            return false;
    }
    return true;
}

bool anyApp(const QStringList& names, const QString& execHint) {
    return !KApplicationTrader::query([&](const KService::Ptr& s) {
        for (const QString& n : names) {
            if (s->name().contains(n, Qt::CaseInsensitive))
                return true;
        }
        return !execHint.isEmpty() && s->exec().contains(execHint, Qt::CaseInsensitive);
    }).isEmpty();
}

} // namespace

AppIntegration::CustomAction AppIntegration::tool(
    const QString& id, const QString& name, const QString& exec, const QString& target, const QString& fallbackCategory) const {
    const QString program = exec.section(QLatin1Char(' '), 0, 0);
    QStringList categories;
    const auto matches = KApplicationTrader::query([&](const KService::Ptr& s) {
        const QString bin = QFileInfo(s->exec().section(QLatin1Char(' '), 0, 0)).fileName();
        return bin == program;
    });
    if (!matches.isEmpty())
        categories = matches.first()->categories();
    if (categories.isEmpty())
        categories = { fallbackCategory };
    return { id, name, materialIconForCategories(categories), exec, target, {}, false, false };
}

void AppIntegration::scanCustomActions() {
    QList<CustomAction> actions;
    // Disk usage analysers.
    for (const auto& [program, id] : { std::pair { "baobab", "tool_baobab" }, { "filelight", "tool_filelight" }, { "k4dirstat", "tool_k4dirstat" } }) {
        if (has(QLatin1String(program))) {
            actions.append(tool(QLatin1String(id), tr("Analyze Disk Usage"), QLatin1String(program) + QStringLiteral(" %f"), QStringLiteral("dir"),
                QStringLiteral("Utility")));
            break;
        }
    }
    // Code editors.
    const QString dev = QStringLiteral("Development");
    if (has(QStringLiteral("code"))) {
        actions.append(tool(QStringLiteral("tool_vscode"), tr("Open with VS Code"), QStringLiteral("code %F"), QStringLiteral("all"), dev));
    } else if (has(QStringLiteral("codium")) || has(QStringLiteral("vscodium"))) {
        const QString cmd = has(QStringLiteral("codium")) ? QStringLiteral("codium") : QStringLiteral("vscodium");
        actions.append(tool(QStringLiteral("tool_vscodium"), tr("Open with VSCodium"), cmd + QStringLiteral(" %F"), QStringLiteral("all"), dev));
    } else if (has(QStringLiteral("code-insiders"))) {
        actions.append(tool(QStringLiteral("tool_vscode_insiders"), tr("Open with VS Code Insiders"), QStringLiteral("code-insiders %F"),
            QStringLiteral("all"), dev));
    } else if (has(QStringLiteral("cursor"))) {
        actions.append(tool(QStringLiteral("tool_cursor"), tr("Open with Cursor"), QStringLiteral("cursor %F"), QStringLiteral("all"), dev));
    } else if (has(QStringLiteral("subl"))) {
        actions.append(tool(QStringLiteral("tool_sublime"), tr("Open with Sublime Text"), QStringLiteral("subl %F"), QStringLiteral("all"), dev));
    }

    // User scripts.
    QSet<QString> seenScripts;
    for (const QString& dir : { scriptsFolder(), paths::home() + QStringLiteral("/.local/share/nautilus/scripts") }) {
        if (!QFileInfo(dir).isDir()) {
            QDir().mkpath(dir);
            continue;
        }
        const auto entries = QDir(dir).entryInfoList(QDir::Files | QDir::Executable, QDir::Name);
        for (const QFileInfo& script : entries) {
            if (seenScripts.contains(script.fileName()))
                continue;
            seenScripts.insert(script.fileName());
            QString name = script.fileName();
            if (name.endsWith(QLatin1String(".sh")))
                name.chop(3);
            name.replace(QLatin1Char('_'), QLatin1Char(' '));
            actions.append({ QStringLiteral("script:") + script.absoluteFilePath(), name, QStringLiteral("terminal"),
                process::shellQuote(script.absoluteFilePath()) + QStringLiteral(" %F"), QStringLiteral("all"), {}, true, false });
        }
    }

    // Atlas's own actions and file-manager-actions; KDE's service menus come
    // from KFileItemActions (addServiceMenuActions).
    const QString home = paths::home();
    for (const QString& dir : { home + QStringLiteral("/.local/share/atlas/actions"), home + QStringLiteral("/.local/share/file-manager/actions") }) {
        const auto files = QDir(dir).entryInfoList({ QStringLiteral("*.desktop") }, QDir::Files, QDir::Name);
        for (const QFileInfo& info : files) {
            KDesktopFile file(info.absoluteFilePath());
            const KConfigGroup entry = file.desktopGroup();
            const QStringList mimes = entry.readXdgListEntry(QStringLiteral("MimeType"));
            const QStringList actionNames = entry.readXdgListEntry(QStringLiteral("Actions"));
            const QString fileName = info.fileName();
            const auto add = [&](const QString& id, const KConfigGroup& group) {
                const QString name = group.readEntry(QStringLiteral("Name"));
                const QString exec = group.readEntry(QStringLiteral("Exec"));
                const QString icon = group.readEntry(QStringLiteral("Icon"));
                if (name.isEmpty() || exec.isEmpty())
                    return;
                actions.append({ id, name, icon.isEmpty() ? QStringLiteral("extension") : icon, exec, QStringLiteral("all"), mimes, false, !icon.isEmpty() });
            };
            if (actionNames.isEmpty()) {
                add(QStringLiteral("desktop:") + fileName, entry);
            } else {
                for (const QString& act : actionNames)
                    add(QStringLiteral("desktop:%1:%2").arg(fileName, act), file.actionGroup(act));
            }
        }
    }
    m_customActions = actions;
}

QVariantList AppIntegration::getCustomActions(const QString& currentDir, const QStringList& selectedPaths, bool isDir, const QString& mimeType) {
    scanCustomActions();
    QVariantList out;
    for (const CustomAction& a : std::as_const(m_customActions)) {
        if (a.target == QLatin1String("dir") && !isDir && !selectedPaths.isEmpty())
            continue;
        if (a.target == QLatin1String("file") && isDir)
            continue;
        const bool mimeOk = a.mimeTypes.isEmpty() || mimeType.isEmpty() || std::any_of(a.mimeTypes.begin(), a.mimeTypes.end(), [&](const QString& m) {
            return m == QLatin1String("*/*") || m == mimeType || (m.endsWith(QLatin1String("/*")) && mimeType.startsWith(m.chopped(1)));
        });
        if (!mimeOk)
            continue;
        out.append(QVariantMap {
            { QStringLiteral("id"), a.id },
            { QStringLiteral("name"), a.name },
            { QStringLiteral("icon"), a.icon },
            { QStringLiteral("themeIcon"), a.themeIcon },
            { QStringLiteral("isScript"), a.isScript },
        });
    }
    addServiceMenuActions(currentDir, selectedPaths, out);

    // Some apps install the same action as a Nautilus script and a KDE
    // service menu; keep the service menu, which brings its icon.
    QSet<QString> serviceNames;
    for (const QVariant& v : std::as_const(out)) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("id")).toString().startsWith(QLatin1String("service:")))
            serviceNames.insert(m.value(QStringLiteral("name")).toString());
    }
    out.erase(std::remove_if(out.begin(), out.end(), [&](const QVariant& v) {
        const QVariantMap m = v.toMap();
        return m.value(QStringLiteral("isScript")).toBool() && serviceNames.contains(m.value(QStringLiteral("name")).toString());
    }), out.end());
    return out;
}

void AppIntegration::addServiceMenuActions(const QString& currentDir, const QStringList& selectedPaths, QVariantList& out) {
    if (m_serviceMenu)
        m_serviceMenu->deleteLater();
    m_serviceActions.clear();
    if (!m_serviceMenus)
        m_serviceMenus = new KFileItemActions(this);

    KFileItemList items;
    for (const QString& path : selectedPaths.isEmpty() ? QStringList { currentDir } : selectedPaths) {
        if (!path.isEmpty())
            items.append(KFileItem(paths::toUrl(path)));
    }
    if (items.isEmpty())
        return;
    m_serviceMenus->setItemListProperties(KFileItemListProperties(items));
    if (!currentDir.isEmpty())
        m_serviceMenus->setCurrentWorkingDirectory(paths::toUrl(currentDir));

    m_serviceMenu = new QMenu();
    m_serviceMenus->addActionsTo(m_serviceMenu, KFileItemActions::MenuActionSource::Services);

    // Atlas's menu is flat: submenus are opened out in place.
    int next = 0;
    const std::function<void(QMenu*)> collect = [&](QMenu* menu) {
        for (QAction* action : menu->actions()) {
            if (action->isSeparator() || !action->isVisible())
                continue;
            if (action->menu()) {
                collect(action->menu());
                continue;
            }
            const QString id = QStringLiteral("service:%1").arg(next++);
            m_serviceActions.insert(id, action);
            const QString icon = action->icon().name();
            out.append(QVariantMap {
                { QStringLiteral("id"), id },
                { QStringLiteral("name"), QString(action->text()).remove(QLatin1Char('&')) },
                { QStringLiteral("icon"), icon.isEmpty() ? QStringLiteral("extension") : icon },
                { QStringLiteral("themeIcon"), !icon.isEmpty() },
                { QStringLiteral("isScript"), false },
            });
        }
    };
    collect(m_serviceMenu);
}

void AppIntegration::executeCustomAction(const QString& actionId, const QString& currentDir, const QStringList& selected) const {
    if (const QPointer<QAction> service = m_serviceActions.value(actionId)) {
        service->trigger();
        return;
    }
    const auto it = std::find_if(m_customActions.begin(), m_customActions.end(), [&](const CustomAction& a) { return a.id == actionId; });
    if (it == m_customActions.end())
        return;
    const QString primary = selected.isEmpty() ? currentDir : selected.first();
    const QString dirPath = selected.size() == 1 && QFileInfo(selected.first()).isDir() ? selected.first() : currentDir;
    QStringList quotedPaths;
    QStringList quotedUrls;
    for (const QString& p : selected.isEmpty() ? QStringList { currentDir } : selected) {
        quotedPaths.append(process::shellQuote(p));
        quotedUrls.append(process::shellQuote(fileUrl(p)));
    }
    QString cmd = it->exec;
    cmd.replace(QStringLiteral("%f"), process::shellQuote(primary));
    cmd.replace(QStringLiteral("%F"), quotedPaths.join(QLatin1Char(' ')));
    cmd.replace(QStringLiteral("%u"), process::shellQuote(fileUrl(primary)));
    cmd.replace(QStringLiteral("%U"), quotedUrls.join(QLatin1Char(' ')));
    cmd.replace(QStringLiteral("%d"), process::shellQuote(dirPath)).replace(QStringLiteral("%D"), process::shellQuote(dirPath));
    cmd.replace(QStringLiteral("%n"), process::shellQuote(paths::fileName(primary)));
    for (const char* code : { "%i", "%c", "%k", "%m" })
        cmd.remove(QLatin1String(code));
    const QString joined = selected.join(QLatin1Char('\n'));
    process::spawn(QStringLiteral("/bin/sh"), { QStringLiteral("-c"), cmd }, dirPath,
        {
            { QStringLiteral("NAUTILUS_SCRIPT_SELECTED_FILE_PATHS"), joined },
            { QStringLiteral("NAUTILUS_SCRIPT_CURRENT_URI"), fileUrl(currentDir) },
            { QStringLiteral("ATLAS_SELECTED_PATHS"), joined },
            { QStringLiteral("ATLAS_CURRENT_DIR"), currentDir },
            { QStringLiteral("PRISM_SELECTED_PATHS"), joined },
            { QStringLiteral("PRISM_CURRENT_DIR"), currentDir },
        });
}

QVariantList AppIntegration::getAppsForFile(const QString& filePath) const {
    if (filePath.isEmpty())
        return {};
    const QString mime = QMimeDatabase().mimeTypeForFile(filePath).name();
    QVariantList out;
    for (const auto& s : KApplicationTrader::queryByMimeType(mime)) {
        out.append(QVariantMap {
            { QStringLiteral("name"), s->name() },
            { QStringLiteral("icon"), s->icon() },
            { QStringLiteral("exec"), s->exec() },
            { QStringLiteral("desktopFile"), s->entryPath() },
        });
    }
    return out;
}

QVariantList AppIntegration::getAvailableSharingServices() const {
    const QString home = paths::home();
    const auto service = [](const char* id, const QString& name, const char* icon) {
        return QVariantMap { { QStringLiteral("id"), QLatin1String(id) }, { QStringLiteral("name"), name }, { QStringLiteral("icon"), QLatin1String(icon) } };
    };
    QVariantList services;
    const bool localSend = has(QStringLiteral("localsend")) || has(QStringLiteral("localsend_app"))
        || QFileInfo::exists(home + QStringLiteral("/.local/share/flatpak/app/org.localsend.localsend_app"))
        || QFileInfo::exists(QStringLiteral("/var/lib/flatpak/app/org.localsend.localsend_app")) || anyApp({ QStringLiteral("LocalSend") }, QStringLiteral("localsend"));
    if (localSend)
        services.append(service("localsend", QStringLiteral("LocalSend"), "wifi_tethering"));
    if (has(QStringLiteral("kdeconnect-handler")) || has(QStringLiteral("kdeconnect-cli")) || has(QStringLiteral("kdeconnect-app"))
        || anyApp({ QStringLiteral("KDE Connect") }, QStringLiteral("kdeconnect")))
        services.append(service("kdeconnect", QStringLiteral("KDE Connect"), "phone_android"));
    if (has(QStringLiteral("rquickshare")) || has(QStringLiteral("nearbyshare")) || has(QStringLiteral("warpinator"))
        || anyApp({ QStringLiteral("Quick Share"), QStringLiteral("Nearby Share"), QStringLiteral("Warpinator") }, {}))
        services.append(service("quickshare", QStringLiteral("Quick Share"), "share"));
    if (has(QStringLiteral("gnome-bluetooth-sendto")) || has(QStringLiteral("bluetooth-sendto")) || has(QStringLiteral("blueman-sendto")))
        services.append(service("bluetooth", QStringLiteral("Bluetooth"), "bluetooth"));
    if (has(QStringLiteral("xdg-email")) || has(QStringLiteral("thunderbird")))
        services.append(service("email", tr("Email"), "mail"));
    // Always offer something to send to.
    if (services.isEmpty()) {
        services.append(service("email", tr("Email"), "mail"));
        services.append(service("localsend", QStringLiteral("LocalSend"), "wifi_tethering"));
        services.append(service("kdeconnect", QStringLiteral("KDE Connect"), "phone_android"));
    }
    return services;
}

void AppIntegration::shareFiles(const QString& serviceId, const QStringList& list) const {
    if (list.isEmpty())
        return;
    const auto firstOf = [](const QStringList& programs) {
        for (const QString& p : programs) {
            if (has(p))
                return p;
        }
        return programs.last();
    };
    if (serviceId == QLatin1String("localsend")) {
        if (has(QStringLiteral("localsend")) || has(QStringLiteral("localsend_app")))
            process::spawn(firstOf({ QStringLiteral("localsend"), QStringLiteral("localsend_app") }), list);
        else
            process::spawn(QStringLiteral("flatpak"), QStringList { QStringLiteral("run"), QStringLiteral("org.localsend.localsend_app") } + list);
    } else if (serviceId == QLatin1String("kdeconnect")) {
        if (has(QStringLiteral("kdeconnect-handler")))
            process::spawn(QStringLiteral("kdeconnect-handler"), list);
        else if (has(QStringLiteral("kdeconnect-cli")))
            process::spawn(QStringLiteral("kdeconnect-cli"), QStringList { QStringLiteral("--share") } + list);
        else
            process::spawn(QStringLiteral("kdeconnect-app"), list);
    } else if (serviceId == QLatin1String("quickshare")) {
        process::spawn(firstOf({ QStringLiteral("rquickshare"), QStringLiteral("warpinator"), QStringLiteral("nearbyshare") }), list);
    } else if (serviceId == QLatin1String("bluetooth")) {
        process::spawn(firstOf({ QStringLiteral("gnome-bluetooth-sendto"), QStringLiteral("bluetooth-sendto"), QStringLiteral("blueman-sendto") }), list);
    } else if (serviceId == QLatin1String("email")) {
        QStringList args;
        for (const QString& p : list)
            args << QStringLiteral("--attach") << p;
        process::spawn(QStringLiteral("xdg-email"), args);
    }
}

void AppIntegration::openWithDefault(const QString& filePath) const {
    const QUrl url = paths::toUrl(filePath);
    const QString mime = url.isLocalFile() ? QMimeDatabase().mimeTypeForFile(url.toLocalFile()).name() : QString();
    // Terminal handlers go through MimeService so $TERMINAL is honoured.
    if (const KService::Ptr handler = mime.isEmpty() ? KService::Ptr() : KApplicationTrader::preferredService(mime); handler && handler->terminal()) {
        MimeService::launch(handler, { url });
        return;
    }
    auto* job = new KIO::OpenUrlJob(url, mime);
    job->setUiDelegate(nullptr);
    job->setRunExecutables(false);
    connect(job, &KJob::result, job, [url](KJob* j) {
        if (j->error())
            process::spawn(QStringLiteral("xdg-open"), { url.toString() });
    });
    job->start();
}

void AppIntegration::openWithApp(const QString& execLine, const QString& filePath) const {
    QString cmd = execLine;
    cmd.replace(QStringLiteral("%f"), process::shellQuote(filePath)).replace(QStringLiteral("%F"), process::shellQuote(filePath));
    cmd.replace(QStringLiteral("%u"), process::shellQuote(fileUrl(filePath))).replace(QStringLiteral("%U"), process::shellQuote(fileUrl(filePath)));
    for (const char* code : { "%i", "%c", "%k", "%m" })
        cmd.remove(QLatin1String(code));
    process::spawn(QStringLiteral("/bin/sh"), { QStringLiteral("-c"), cmd });
}

void AppIntegration::openInTerminal(const QString& directoryPath) const {
    const QUrl url = paths::toUrl(directoryPath);
    process::openTerminal(url.isLocalFile() ? url.toLocalFile() : paths::home());
}

bool AppIntegration::isRunnable(const QString& filePath) const {
    const QFileInfo info(filePath);
    if (!info.isFile() || !info.isExecutable())
        return false;
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(filePath);
    for (const char* runnable : { "application/x-executable", "application/x-pie-executable", "application/x-sharedlib", "application/x-shellscript" }) {
        if (mime.inherits(QLatin1String(runnable)))
            return true;
    }
    if (!mime.inherits(QStringLiteral("text/plain")))
        return false;
    QFile file(filePath);
    return file.open(QIODevice::ReadOnly) && file.read(2) == "#!";
}

void AppIntegration::runExecutable(const QString& filePath, bool inTerminal) const {
    const QString target = paths::cleanPath(filePath);
    const QString working = paths::parent(target);
    if (inTerminal)
        process::openTerminal(working, { target });
    else
        process::spawn(target, {}, working);
}

void AppIntegration::openNewWindow(const QString& path) const {
    // --new-window: the new window shows just this folder and leaves this
    // window's saved tabs alone.
    QStringList args { QStringLiteral("--new-window") };
    if (!path.isEmpty())
        args << path;
    process::spawn(QCoreApplication::applicationFilePath(), args);
}

QString AppIntegration::scriptsFolderPath() const {
    return scriptsFolder();
}

void AppIntegration::openScriptsFolder() const {
    QDir().mkpath(scriptsFolder());
    openNewWindow(scriptsFolder());
}

int AppIntegration::handleCustomProtocol(const QString& uri) const {
    QString s = uri.trimmed().toLower();
    if (!s.startsWith(QLatin1String("atlas://")))
        return 0;
    s = s.mid(8);
    while (s.endsWith(QLatin1Char('/')))
        s.chop(1);
    const QByteArray rest = s.toUtf8();
    if (matchesXor(rest, { 0x39, 0x3b, 0x3f, 0x36, 0x3f, 0x29, 0x2e, 0x33, 0x3b }))
        return 1;
    if (matchesXor(rest, { 0x3E, 0x33, 0x34, 0x35 }))
        return 2;
    return 0;
}

QString AppIntegration::getSystemGeometry(int index) const {
    switch (index) {
    case 1:
        return decode(geometry::k1);
    case 2:
        return decode(geometry::k2);
    case 3:
        return decode(geometry::k3);
    case 4:
        return decode(geometry::k4);
    case 5:
        return decode(geometry::k5);
    default:
        return {};
    }
}

bool AppIntegration::isPapirusAvailable() const {
    return PapirusWatcher::instance()->active();
}

QString AppIntegration::currentPapirusColor() const {
    return PapirusWatcher::instance()->currentColor();
}

QStringList AppIntegration::availablePapirusColors() const {
    return PapirusWatcher::instance()->availableColors();
}

bool AppIntegration::setPapirusColor(const QString& color) const {
    return PapirusWatcher::instance()->setColor(color);
}

void AppIntegration::reloadIconTheme() const {
    PapirusWatcher::instance()->reload();
}

} // namespace atlas
