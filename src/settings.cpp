#include "settings.h"

#include <QSettings>

namespace nextray {

using namespace Qt::StringLiterals;

Settings Settings::load()
{
    const QSettings settings;
    Settings s;
    s.startAtLogin = settings.value(u"startAtLogin"_s, s.startAtLogin).toBool();
    s.notifications = settings.value(u"notifications"_s, s.notifications).toBool();
    return s;
}

void Settings::save() const
{
    QSettings settings;
    settings.setValue(u"startAtLogin"_s, startAtLogin);
    settings.setValue(u"notifications"_s, notifications);
}

} // namespace nextray
