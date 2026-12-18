#pragma once

namespace nextray {

struct Settings {
    bool startAtLogin = true;
    bool notifications = true; // when NextDNS is turned on or off, or its profile changes; errors are always shown

    // Kept in ~/.config/nextray/nextray.conf.
    static Settings load();
    void save() const;
};

using BoolSetting = bool Settings::*; // names one of the settings

} // namespace nextray
