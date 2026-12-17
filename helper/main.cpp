// nextray-helper: the part of Nextray that runs as root, through pkexec. The polkit action
// io.github.almeidx.nextray.manage lets the active local session run it without a password, so it takes no paths,
// options or free text: one of the commands in helperprotocol.h, and a profile ID that must be alphanumeric. It runs
// nextdns and systemctl by absolute path with fixed arguments; their output is passed on for the GUI to show.

#include "helperprotocol.h"

#include <fcntl.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <print>
#include <string>
#include <string_view>

namespace {

using namespace nextray;

constexpr const char *kNextDns = NEXTRAY_NEXTDNS;
constexpr const char *kSystemctl = NEXTRAY_SYSTEMCTL;
constexpr const char *kUnit = "nextdns.service";

enum class Output { Inherit, Discard };

// Runs argv[0] (an absolute path) and waits for it. True when it exits with status 0.
bool run(std::initializer_list<const char *> args, Output output = Output::Inherit)
{
    // posix_spawn takes char *const[]; the strings are never written to.
    char *argv[8] = {};
    size_t argc = 0;
    for (const char *arg : args)
        argv[argc++] = const_cast<char *>(arg);

    posix_spawn_file_actions_t actions;
    posix_spawn_file_actions_init(&actions);
    if (output == Output::Discard) {
        posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, "/dev/null", O_WRONLY, 0);
        posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
    }
    pid_t pid = 0;
    const int error = posix_spawn(&pid, argv[0], &actions, nullptr, argv, environ);
    posix_spawn_file_actions_destroy(&actions);
    if (error != 0) {
        std::println(stderr, "{}: {}", argv[0], std::strerror(error));
        return false;
    }
    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR)
            return false;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

std::string_view trim(std::string_view text)
{
    const size_t begin = text.find_first_not_of(" \t\r");
    if (begin == std::string_view::npos)
        return {};
    return text.substr(begin, text.find_last_not_of(" \t\r") - begin + 1);
}

// Whether the nextdns configuration has auto-activate on: the daemon then points the system resolver at itself when it
// starts and restores it when it stops. Off by default.
bool autoActivate()
{
    const int fd = open(NEXTRAY_CONFIG, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return false;
    char buffer[65536];
    size_t size = 0;
    while (size < sizeof buffer) {
        const ssize_t n = read(fd, buffer + size, sizeof buffer - size);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0)
            break;
        size += static_cast<size_t>(n);
    }
    close(fd);

    bool on = false;
    std::string_view text(buffer, size);
    while (!text.empty()) {
        const size_t end = text.find('\n');
        const std::string_view line = trim(text.substr(0, end));
        text = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
        // "auto-activate true", possibly followed by a "# comment".
        constexpr std::string_view key = "auto-activate";
        if (line.starts_with(key) && line.size() > key.size() && (line[key.size()] == ' ' || line[key.size()] == '\t')) {
            const std::string_view value = trim(line.substr(key.size()));
            on = value.substr(0, value.find_first_of(" \t#")) == "true";
        }
    }
    return on;
}

int turnOn()
{
    // Without auto-activate, a running nextdns would not be used: queries would still go to the old resolver.
    if (!autoActivate() && !run({kNextDns, "config", "set", "-auto-activate=true"}))
        return helper::kFailed;
    // `nextdns install` writes the unit file, enables and starts it, with the configuration as it is.
    if (!run({kSystemctl, "cat", kUnit}, Output::Discard))
        return run({kNextDns, "install"}) ? 0 : helper::kFailed;
    return run({kSystemctl, "enable", "--now", kUnit}) ? 0 : helper::kFailed;
}

int turnOff()
{
    // With auto-activate, nextdns restores the previous resolver as it exits.
    return run({kSystemctl, "disable", "--now", kUnit}) ? 0 : helper::kFailed;
}

int setProfile(std::string_view id)
{
    // Replaces the profile without a condition; conditional ones (`<condition>=<id>`) are kept.
    const std::string option = "-profile=" + std::string(id);
    if (!run({kNextDns, "config", "set", option.c_str()}))
        return helper::kFailed;
    // nextdns reads its configuration once, at start.
    return run({kSystemctl, "try-restart", kUnit}) ? 0 : helper::kFailed;
}

} // namespace

int main(int argc, char *argv[])
{
    if (geteuid() != 0) {
        std::println(stderr, "nextray-helper: must run as root, through pkexec");
        return helper::kUsage;
    }
    // nextdns rewrites its configuration file, which the GUI must still be able to read.
    umask(022);

    const std::string_view command = argc > 1 ? argv[1] : "";
    if (argc == 2 && command == helper::kOn)
        return turnOn();
    if (argc == 2 && command == helper::kOff)
        return turnOff();
    if (argc == 3 && command == helper::kProfile && helper::isProfileId(argv[2]))
        return setProfile(argv[2]);
    std::println(stderr, "usage: nextray-helper on | off | profile <id>");
    return helper::kUsage;
}
