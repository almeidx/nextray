#include "app.h"

#include "autostart.h"
#include "connectiontest.h"
#include "icons.h"
#include "mainwindow.h"
#include "notifier.h"

#include <QAction>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QIcon>
#include <QMenu>
#include <QMessageBox>
#include <QMetaClassInfo>
#include <QSystemTrayIcon>

#include <chrono>
#include <utility>

namespace nextray {
namespace {

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

// Where the running Nextray is on the session bus.
const auto kDBusService = u"io.github.almeidx.Nextray"_s;
const auto kDBusPath = u"/Nextray"_s;

} // namespace

bool App::claimInstance()
{
    return QDBusConnection::sessionBus().registerService(kDBusService);
}

bool App::send(Request request)
{
    const char *interface = staticMetaObject.classInfo(staticMetaObject.indexOfClassInfo("D-Bus Interface")).value();
    const char *method = request == Request::Toggle ? "toggle" : "showWindow"; // the scriptable methods, as handle() calls them
    const QDBusMessage call = QDBusMessage::createMethodCall(kDBusService, kDBusPath, QLatin1StringView(interface),
                                                             QLatin1StringView(method));
    return QDBusConnection::sessionBus().call(call).type() != QDBusMessage::ErrorMessage;
}

App::App() : nextDns_(new NextDns(this)), test_(new ConnectionTest(this)), notifier_(new Notifier(this))
{
    settings_ = Settings::load();
    updateAutostart();
    createTray();

    notifyTimer_.setSingleShot(true);
    notifyTimer_.setInterval(800ms);
    connect(&notifyTimer_, &QTimer::timeout, this, &App::notifyState);

    connect(nextDns_, &NextDns::changed, this, &App::nextDnsChanged);
    connect(nextDns_, &NextDns::failed, this, [this](NextDns::Operation operation, const QString &error) {
        switch (operation) {
        case NextDns::Operation::TurnOn:
            notifier_->error(tr("Could not turn on NextDNS"), error);
            break;
        case NextDns::Operation::TurnOff:
            notifier_->error(tr("Could not turn off NextDNS"), error);
            break;
        case NextDns::Operation::SetProfile:
            notifier_->error(tr("Could not change the NextDNS profile"), error);
            break;
        }
    });
    connect(test_, &ConnectionTest::started, this, [this] { testAction_->setEnabled(false); });
    connect(test_, &ConnectionTest::finished, this, &App::testFinished);
    nextDnsChanged();

    QDBusConnection::sessionBus().registerObject(kDBusPath, this, QDBusConnection::ExportScriptableInvokables);
}

App::~App()
{
    delete window_; // it refers to nextDns_
}

void App::handle(Request request)
{
    switch (request) {
    case Request::ShowWindow:
        showWindow();
        break;
    case Request::Toggle:
        toggle();
        break;
    }
}

void App::showWindow()
{
    if (window_) {
        window_->raise();
        window_->activateWindow();
        return;
    }
    auto *window = new MainWindow(nextDns_, test_, settings_);
    window_ = window;
    connect(window, &MainWindow::toggleRequested, this, &App::toggle);
    connect(window, &MainWindow::profileRequested, nextDns_, &NextDns::setProfile);
    connect(window, &MainWindow::testRequested, this, [this] { startTest(false); });
    connect(window, &MainWindow::settingEdited, this, &App::setSetting);
    window->show();
}

void App::toggle()
{
    nextDns_->toggle();
}

void App::createTray()
{
    menu_ = std::make_unique<QMenu>();
    statusAction_ = menu_->addAction(QString());
    statusAction_->setEnabled(false);
    toggleAction_ = menu_->addAction(QString(), this, &App::toggle);
    testAction_ = menu_->addAction(QIcon::fromTheme(u"network-connect"_s), tr("Test Connection"), this, [this] { startTest(true); });
    menu_->addSeparator();
    menu_->addAction(stateIcon(true), tr("Open Nextray"), this, &App::showWindow);
    menu_->addAction(QIcon::fromTheme(u"help-about"_s), tr("About Nextray"), this, &App::showAbout);
    menu_->addAction(QIcon::fromTheme(u"application-exit"_s), tr("Quit"), qApp, &QCoreApplication::quit);

    tray_ = new QSystemTrayIcon(stateIcon(false), this);
    tray_->setContextMenu(menu_.get());
    connect(tray_, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            showWindow();
        else if (reason == QSystemTrayIcon::MiddleClick)
            toggle();
    });
    tray_->show();
}

void App::nextDnsChanged()
{
    updateTray();
    notifyTimer_.start();
}

void App::updateTray()
{
    const NextDns::State state = nextDns_->state();
    QString status = NextDns::stateText(state);
    if (state == NextDns::State::On && !nextDns_->profile().isEmpty())
        status += u" · "_s + nextDns_->profile();
    statusAction_->setText(status);
    toggleAction_->setText(NextDns::toggleText(nextDns_->isOn()));
    toggleAction_->setIcon(QIcon::fromTheme(nextDns_->isOn() ? u"security-low"_s : u"security-high"_s));
    toggleAction_->setEnabled(nextDns_->canChange());
    tray_->setIcon(stateIcon(nextDns_->isOn()));
    tray_->setToolTip(nextDns_->isBusy() ? tr("Nextray: applying changes…") : u"Nextray: "_s + status);
}

void App::notifyState()
{
    const NextDns::State state = nextDns_->state();
    if (nextDns_->isBusy() || state == NextDns::State::Unknown || state == NextDns::State::Starting || state == NextDns::State::Stopping)
        return; // not settled: the next change starts the timer again
    const QString &profile = nextDns_->profile();
    const NextDns::State previous = std::exchange(notifiedState_, state);
    const QString previousProfile = std::exchange(notifiedProfile_, profile);
    if (!std::exchange(notifiedValid_, true))
        return;
    if (state == previous && (state != NextDns::State::On || profile == previousProfile))
        return;

    if (state == NextDns::State::Failed) {
        notifier_->error(tr("NextDNS stopped working"), tr("The nextdns service failed. Its log: journalctl -u nextdns"));
        return;
    }
    if (!settings_.notifications)
        return;
    switch (state) {
    case NextDns::State::On:
        if (previous == NextDns::State::On)
            notifier_->notify(Notifier::Kind::State, tr("NextDNS profile changed"), tr("Profile: %1").arg(profile));
        else
            notifier_->notify(Notifier::Kind::State, tr("NextDNS is on"),
                              profile.isEmpty() ? tr("No profile is set.") : tr("Profile: %1").arg(profile));
        break;
    case NextDns::State::Off:
        notifier_->notify(Notifier::Kind::State, tr("NextDNS is off"), tr("DNS queries no longer go through NextDNS."));
        break;
    case NextDns::State::NotInstalled:
        notifier_->notify(Notifier::Kind::State, tr("NextDNS is not set up"), tr("The nextdns service was removed."));
        break;
    case NextDns::State::Unknown:
    case NextDns::State::Starting:
    case NextDns::State::Stopping:
    case NextDns::State::Failed:
        break;
    }
}

void App::startTest(bool fromTray)
{
    if (test_->isRunning())
        return;
    testFromTray_ = fromTray;
    test_->start();
}

void App::testFinished(const TestResult &result)
{
    testAction_->setEnabled(true);
    if (!testFromTray_)
        return;
    // Good news comes with the app's icon.
    notifier_->notify(Notifier::Kind::Test, result.usingNextDns ? tr("NextDNS works") : tr("NextDNS is not in use"), result.summary(),
                      result.usingNextDns ? QString() : result.iconName());
}

void App::setSetting(BoolSetting setting, bool value)
{
    settings_.*setting = value;
    settings_.save();
    if (setting == &Settings::startAtLogin)
        updateAutostart();
}

void App::updateAutostart()
{
    if (const QString error = applyAutostart(settings_.startAtLogin); !error.isEmpty())
        notifier_->error(tr("Could not set Nextray to start at login"), error);
}

void App::showAbout()
{
    const QString url = u"https://github.com/almeidx/nextray"_s;
    QMessageBox::about(window_, tr("About Nextray"),
                       tr("<h3>Nextray</h3><p>Version %1</p>").arg(QCoreApplication::applicationVersion())
                           + u"<p><a href=\"%1\">%1</a></p>"_s.arg(url));
}

} // namespace nextray
