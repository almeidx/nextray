#include "app.h"
#include "icons.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>

#include <cstdio>
#include <optional>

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

    using nextray::App;
    // Starting it from the menu, without options, opens the window.
    std::optional<App::Request> request;
    if (parser.isSet(toggle))
        request = App::Request::Toggle;
    else if (!parser.isSet(background))
        request = App::Request::ShowWindow;

    if (!QDBusConnection::sessionBus().isConnected()) {
        std::fputs("nextray: no D-Bus session bus\n", stderr);
        return 1;
    }
    if (!App::claimInstance()) // already running
        return !request || App::send(*request) ? 0 : 1;

    App nextray;
    if (request)
        nextray.handle(*request);
    return QApplication::exec();
}
