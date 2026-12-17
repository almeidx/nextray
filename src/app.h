#pragma once

#include "nextdns.h"
#include "settings.h"

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <memory>

class QAction;
class QMenu;
class QSystemTrayIcon;

namespace nextray {

class ConnectionTest;
class MainWindow;
class Notifier;
struct TestResult;

// The tray app. It owns the settings and routes what the tray menu and the window ask for to NextDns and
// ConnectionTest. `nextray --toggle` and a second start reach the running instance over D-Bus.
class App final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.almeidx.Nextray")

public:
    // Where the running Nextray is on the session bus.
    static constexpr QLatin1StringView kDBusService{"io.github.almeidx.Nextray"};
    static constexpr QLatin1StringView kDBusPath{"/Nextray"};
    static QString dbusInterface(); // the class info above

    App();
    ~App() override;

    Q_SCRIPTABLE Q_INVOKABLE void showWindow();
    Q_SCRIPTABLE Q_INVOKABLE void toggle();

private:
    void createTray();
    void nextDnsChanged();
    void updateTray();
    void notifyState();
    void startTest(bool fromTray);
    void testFinished(const TestResult &result);
    void applySettings(const Settings &settings);
    void updateAutostart();
    void showAbout();

    Settings settings_;
    NextDns *nextDns_;
    ConnectionTest *test_;
    Notifier *notifier_;

    std::unique_ptr<QMenu> menu_;
    QAction *statusAction_ = nullptr;
    QAction *toggleAction_ = nullptr;
    QAction *testAction_ = nullptr;
    QSystemTrayIcon *tray_ = nullptr;
    QPointer<MainWindow> window_;

    // State notifications wait for the state to settle, so a restart is not announced as off and on again.
    QTimer notifyTimer_;
    bool notifiedValid_ = false; // the first settled state is only remembered: nothing changed yet
    NextDns::State notifiedState_ = NextDns::State::Unknown;
    QString notifiedProfile_;

    bool toggleWhenKnown_ = false; // --toggle arrived before systemd told the state
    bool testFromTray_ = false; // the result goes to a notification
};

} // namespace nextray
