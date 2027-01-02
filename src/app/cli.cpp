#include "cli.hpp"

#include "util/paths.hpp"

#include <QFileInfo>
#include <QUrl>
#include <cstdio>
#include <cstdlib>

namespace atlas::cli {

namespace {

Options g_options;

const char* const kHelp = R"(Usage: atlas [options] [path]
Atlas: Modern Material 3 File Manager

Options:
  -h, --help             Displays help on commandline options.
  -v, --version          Displays version information.
  -d, --directory <dir>  Initial directory
  --hidden               Show hidden files by default
  --light                Force light theme
  --dark                 Force dark theme
  --tty                  Use the TTY look for this run
  --split <dir>          Open split, with <dir> in the second pane
  --new-window           Open only the given folders; don't save this
                         window's tabs as the session

Choosing files for another program:
  --pick <mode>          Pick instead of browse: open, save or folder.
                         Prints the chosen file:// URIs, one per line,
                         and exits 0; exits 1 if cancelled.
  --multiple             Let open pick more than one file
  --title <text>         Window title
  --accept-label <text>  Label for the accept button
  --filter <filter>      "Label|*.png;*.jpg": a file type to offer, with
                         glob patterns; repeat for more
  --current-filter <n>   Which --filter to start on, from 0
  --name <name>          File name to suggest when saving

Arguments:
  path                   Directory or file path to open)";

QString localPath(const QString& arg) {
    if (arg.startsWith(QLatin1String("file://")))
        return QUrl(arg).toLocalFile();
    return arg;
}

// A folder to open for arg: the folder itself, or a file's folder. Remote
// URLs are opened as given.
QString folderFor(const QString& arg) {
    const QString path = localPath(arg);
    if (paths::isRemote(path))
        return path;
    const QFileInfo info(path);
    if (!info.exists())
        return {};
    const QString abs = info.canonicalFilePath().isEmpty() ? path : info.canonicalFilePath();
    return info.isDir() ? abs : paths::parent(abs);
}

} // namespace

const Options& options() {
    return g_options;
}

void parse(int argc, char** argv, const QString& version) {
    QStringList positional;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QLatin1String("-h") || arg == QLatin1String("--help") || arg == QLatin1String("--help-all")) {
            std::puts(kHelp);
            std::exit(0);
        } else if (arg == QLatin1String("-v") || arg == QLatin1String("--version")) {
            std::printf("atlas %s\n", qPrintable(version));
            std::exit(0);
        } else if (arg == QLatin1String("--hidden")) {
            g_options.showHidden = true;
        } else if (arg == QLatin1String("--light")) {
            g_options.forceLight = true;
        } else if (arg == QLatin1String("--dark")) {
            if (!g_options.forceLight)
                g_options.forceLight = false;
        } else if (arg == QLatin1String("--tty")) {
            g_options.forceTty = true;
        } else if (arg == QLatin1String("--new-window")) {
            g_options.newWindow = true;
        } else if (arg == QLatin1String("--multiple")) {
            g_options.pickMultiple = true;
        } else if (arg == QLatin1String("--pick") || arg == QLatin1String("--title") || arg == QLatin1String("--accept-label")
                   || arg == QLatin1String("--filter") || arg == QLatin1String("--current-filter") || arg == QLatin1String("--name")) {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Missing value after '%s'.\n", qPrintable(arg));
                std::exit(1);
            }
            const QString value = QString::fromLocal8Bit(argv[++i]);
            if (arg == QLatin1String("--pick")) {
                if (value != QLatin1String("open") && value != QLatin1String("save") && value != QLatin1String("folder")) {
                    std::fprintf(stderr, "--pick takes open, save or folder, not '%s'.\n", qPrintable(value));
                    std::exit(1);
                }
                g_options.pickMode = value;
                // A chooser is its own window: it doesn't restore or save tabs.
                g_options.newWindow = true;
            } else if (arg == QLatin1String("--title")) {
                g_options.pickTitle = value;
            } else if (arg == QLatin1String("--accept-label")) {
                g_options.pickAcceptLabel = value;
            } else if (arg == QLatin1String("--filter")) {
                Options::PickFilter filter;
                const qsizetype bar = value.indexOf(QLatin1Char('|'));
                filter.label = bar < 0 ? value : value.left(bar);
                const QString patterns = bar < 0 ? value : value.mid(bar + 1);
                for (const QString& p : patterns.split(QLatin1Char(';'), Qt::SkipEmptyParts))
                    filter.patterns.append(p.trimmed());
                if (!filter.patterns.isEmpty())
                    g_options.pickFilters.append(filter);
            } else if (arg == QLatin1String("--current-filter")) {
                g_options.pickCurrentFilter = value.toInt();
            } else {
                g_options.pickName = value;
            }
        } else if (arg == QLatin1String("--split")) {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Missing value after '%s'.\n", qPrintable(arg));
                std::exit(1);
            }
            const QString dir = localPath(QString::fromLocal8Bit(argv[++i]));
            const QString folder = folderFor(dir);
            g_options.splitDir = folder.isEmpty() ? dir : folder;
        } else if (arg == QLatin1String("-d") || arg == QLatin1String("--directory")) {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Missing value after '%s'.\n", qPrintable(arg));
                std::exit(1);
            }
            const QString dir = localPath(QString::fromLocal8Bit(argv[++i]));
            const QString folder = folderFor(dir);
            g_options.initialDir = folder.isEmpty() ? dir : folder;
        } else if (arg.startsWith(QLatin1String("--directory="))) {
            const QString dir = localPath(arg.mid(12));
            const QString folder = folderFor(dir);
            g_options.initialDir = folder.isEmpty() ? dir : folder;
        } else if (arg.startsWith(QLatin1Char('-')) && arg.size() > 1) {
            std::fprintf(stderr, "Unknown option '%s'.\n", qPrintable(arg));
            std::exit(1);
        } else {
            positional.append(arg);
        }
    }
    if (!positional.isEmpty()) {
        const QString path = localPath(positional.first());
        if (paths::isRecent(path)) {
            g_options.initialDir = paths::recentLocation();
        } else {
            const QString folder = folderFor(path);
            if (!folder.isEmpty())
                g_options.initialDir = folder;
        }
    }
}

} // namespace atlas::cli
