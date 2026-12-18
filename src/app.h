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
    // What a start of nextray can ask of the running one.
    enum class Request { ShowWindow, Toggle };

    // Makes this process the running Nextray on the session bus. False when another process already is.
    static bool claimInstance();
    // Hands `request` to the running Nextray. False when it did not take it.
    static bool send(Request request);

    App();
    ~App() override;

    void handle(Request request);

    // Public for D-Bus only; see handle().
    Q_SCRIPTABLE Q_INVOKABLE void showWindow();
    Q_SCRIPTABLE Q_INVOKABLE void toggle();

private:
    void createTray();
    void nextDnsChanged();
    void updateTray();
    void notifyState();
    void startTest(bool fromTray);
    void testFinished(const TestResult &result);
    void setSetting(BoolSetting setting, bool value);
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

    bool testFromTray_ = false; // the result goes to a notification
};

} // namespace nextray
