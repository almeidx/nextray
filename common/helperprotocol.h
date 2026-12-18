#pragma once

#include <string_view>

// The command line of nextray-helper, which the GUI runs as root through pkexec:
//   nextray-helper on            enable and start the nextdns service, installing it first if needed
//   nextray-helper off           stop and disable it, so it stays off after a reboot
//   nextray-helper profile <id>  make <id> the default profile, restarting the service if it runs
namespace nextray::helper {

inline constexpr std::string_view kOn = "on";
inline constexpr std::string_view kOff = "off";
inline constexpr std::string_view kProfile = "profile";

// Exit codes besides 0.
inline constexpr int kFailed = 1; // a command it ran failed; their output explains why
inline constexpr int kUsage = 64;
// From pkexec itself, which also exits with 127 when it fails.
inline constexpr int kPkexecRefused = 126; // the authorization was refused or dismissed

// NextDNS profile IDs are short alphanumeric strings such as abc123. Anything else is refused, which also keeps an ID
// from reaching the nextdns CLI as an option or as a conditional profile (`<condition>=<id>`).
constexpr bool isProfileId(std::string_view id)
{
    if (id.empty() || id.size() > 32)
        return false;
    for (const char c : id) {
        const bool digit = c >= '0' && c <= '9';
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        if (!digit && !letter)
            return false;
    }
    return true;
}

} // namespace nextray::helper
