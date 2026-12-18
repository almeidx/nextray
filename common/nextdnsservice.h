#pragma once

#include <string_view>

// What the GUI and nextray-helper both know about the nextdns service: its systemd unit and the format of its
// configuration file.
namespace nextray {

inline constexpr char kUnit[] = "nextdns.service";
inline constexpr char kUnitObjectPath[] = "/org/freedesktop/systemd1/unit/nextdns_2eservice"; // kUnit, bus-escaped

// Calls entry(key, value) for every `key value` line of a nextdns configuration, in file order; the last entry of a
// key is the one nextdns uses. A `# comment` after the value is left out.
template<typename Entry>
constexpr void forEachConfigEntry(std::string_view text, Entry entry)
{
    constexpr auto trim = [](std::string_view part) {
        constexpr std::string_view blank = " \t\r";
        const size_t begin = part.find_first_not_of(blank);
        return begin == std::string_view::npos ? std::string_view() : part.substr(begin, part.find_last_not_of(blank) - begin + 1);
    };
    while (!text.empty()) {
        const size_t end = text.find('\n');
        const std::string_view line = trim(text.substr(0, end));
        text = end == std::string_view::npos ? std::string_view() : text.substr(end + 1);
        const size_t separator = line.find_first_of(" \t");
        if (separator == std::string_view::npos)
            continue;
        const std::string_view value = line.substr(separator + 1);
        entry(line.substr(0, separator), trim(value.substr(0, value.find('#'))));
    }
}

} // namespace nextray
