#include "app.h"
#include "icons.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QDBusMessage>

#include <cstdio>

int main(int argc, char *argv[])
{
    using namespace Qt::StringLiterals;

    QApplication app(argc, argv);
    QApplication::setApplicationName(u"nextray"_s);
    QApplication::setApplicationDisplayName(u"Nextray"_s);
    QApplication::setOrganizationName(u"nextray"_s);
    QApplication::setApplicationVersion(QStringLiteral(NEXTRAY_VERSION));
    QGuiApplication::setDesktopFileName(u"nextray"_s);
    QApplication::setWindowIcon(nextray::stateIcon(true));
    QApplication::setQuitOnLastWindowClosed(false); // lives in the tray

    QCommandLineParser parser;
    parser.setApplicationDescription(QCoreApplication::translate("main", "NextDNS in the KDE Plasma system tray."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption toggle(u"toggle"_s, QCoreApplication::translate("main", "Turn NextDNS on or off."));
    const QCommandLineOption background(u"background"_s, QCoreApplication::translate("main", "Start in the tray, without the window."));
    parser.addOptions({toggle, background});
    parser.process(app);

    const QString service = nextray::App::kDBusService;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        std::fputs("nextray: no D-Bus session bus\n", stderr);
        return 1;
    }
    if (!bus.registerService(service)) {
        // Already running: hand the request over. Starting it again from the menu opens its window.
        if (parser.isSet(background) && !parser.isSet(toggle))
            return 0;
        const QDBusMessage call = QDBusMessage::createMethodCall(service, nextray::App::kDBusPath, nextray::App::dbusInterface(),
                                                                 parser.isSet(toggle) ? u"toggle"_s : u"showWindow"_s);
        return bus.call(call).type() == QDBusMessage::ErrorMessage ? 1 : 0;
    }

    nextray::App nextray;
    if (parser.isSet(toggle))
        nextray.toggle();
    else if (!parser.isSet(background))
        nextray.showWindow();
    return QApplication::exec();
}
