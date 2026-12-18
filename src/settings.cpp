#include "settings.h"

#include <QSettings>

namespace nextray {

namespace {

using namespace Qt::StringLiterals;

struct Field {
    QLatin1StringView key;
    BoolSetting value;
};
constexpr Field kFields[] = {
    {.key = "startAtLogin"_L1, .value = &Settings::startAtLogin},
    {.key = "notifications"_L1, .value = &Settings::notifications},
};

} // namespace

Settings Settings::load()
{
    const QSettings stored;
    Settings settings;
    for (const Field &field : kFields)
        settings.*field.value = stored.value(field.key, settings.*field.value).toBool();
    return settings;
}

void Settings::save() const
{
    QSettings stored;
    for (const Field &field : kFields)
        stored.setValue(field.key, this->*field.value);
}

} // namespace nextray
