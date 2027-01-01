#include "stderrfilter.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/prctl.h>
#include <unistd.h>

namespace atlas::stderrfilter {

namespace {

// libav prefixes every line it logs with its context: "[name @ 0x55...] ".
bool isLibavLine(const std::string& line) {
    if (line.empty() || line.front() != '[')
        return false;
    const auto close = line.find(']');
    if (close == std::string::npos)
        return false;
    const auto at = line.find(" @ 0x");
    return at != std::string::npos && at < close;
}

void writeAll(int fd, const char* data, size_t size) {
    while (size > 0) {
        const ssize_t n = ::write(fd, data, size);
        if (n <= 0)
            return;
        data += n;
        size -= static_cast<size_t>(n);
    }
}

// Runs in the child: copies the pipe to the real stderr line by line until
// every writer (Atlas and the workers it started) has closed it.
[[noreturn]] void filterLoop(int in, int out) {
    std::string pending;
    char buf[4096];
    for (;;) {
        const ssize_t n = ::read(in, buf, sizeof buf);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        pending.append(buf, static_cast<size_t>(n));
        size_t start = 0;
        for (size_t nl; (nl = pending.find('\n', start)) != std::string::npos; start = nl + 1) {
            const std::string line = pending.substr(start, nl + 1 - start);
            if (!isLibavLine(line))
                writeAll(out, line.data(), line.size());
        }
        pending.erase(0, start);
        // A long line with no end yet: pass it on rather than hold it.
        if (pending.size() > sizeof buf && !isLibavLine(pending)) {
            writeAll(out, pending.data(), pending.size());
            pending.clear();
        }
    }
    if (!pending.empty() && !isLibavLine(pending))
        writeAll(out, pending.data(), pending.size());
    ::_exit(0);
}

} // namespace

void install() {
    if (const char* keep = std::getenv("ATLAS_FFMPEG_LOGS"); keep && std::strcmp(keep, "0") != 0)
        return;
    int fds[2];
    if (::pipe(fds) != 0)
        return;
    const int realErr = ::dup(STDERR_FILENO);
    if (realErr < 0) {
        ::close(fds[0]);
        ::close(fds[1]);
        return;
    }
    const pid_t pid = ::fork();
    if (pid < 0) {
        ::close(fds[0]);
        ::close(fds[1]);
        ::close(realErr);
        return;
    }
    if (pid == 0) {
        ::close(fds[1]);
        // Keep the terminal's Ctrl+C from killing the filter before Atlas
        // has written its last words; it ends on its own at end of input.
        ::setpgid(0, 0);
        ::prctl(PR_SET_NAME, "atlas-stderr");
        filterLoop(fds[0], realErr);
    }
    ::close(fds[0]);
    ::dup2(fds[1], STDERR_FILENO);
    ::close(fds[1]);
    ::close(realErr);
}

} // namespace atlas::stderrfilter
