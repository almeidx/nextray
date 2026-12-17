#pragma once

#include <QIcon>
#include <QString>

namespace nextray {

// The app icon, also shown in the tray while NextDNS is on, or its grey version for while it is off. Both come from
// the resources rather than the icon theme: the tray then gets pixmaps instead of an icon name, which Plasma could only
// resolve for an installed copy.
inline const QIcon &stateIcon(bool on)
{
    static const QIcon onIcon(QStringLiteral(":/icons/hicolor/scalable/apps/nextray.svg"));
    static const QIcon offIcon(QStringLiteral(":/nextray-off.svg"));
    return on ? onIcon : offIcon;
}

} // namespace nextray
