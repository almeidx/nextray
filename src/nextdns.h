#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class QProcess;

namespace nextray {

// The nextdns service as systemd sees it, and the default profile in the nextdns configuration file. State changes
// arrive as systemd D-Bus signals, so nothing is polled. Changes are made by nextray-helper, run as root by pkexec.
class NextDns final : public QObject {
    Q_OBJECT

public:
    enum class State {
        Unknown, // systemd has not answered yet, or cannot be reached
        NotInstalled, // no nextdns.service unit; turning on installs it
        Off,
        Starting,
        On,
        Stopping,
        Failed, // the service exited with an error
    };
    enum class Operation { TurnOn, TurnOff, SetProfile };

    explicit NextDns(QObject *parent = nullptr);

    State state() const { return state_; }
    bool isOn() const { return state_ == State::On || state_ == State::Starting; }
    // The profile for queries no conditional profile matches; empty when none is set.
    const QString &profile() const { return profile_; }
    // nextray-helper is running. Requests made meanwhile are ignored.
    bool isBusy() const { return helper_ != nullptr; }
    // A change can start now: the state is known and nextray-helper is idle.
    bool canChange() const { return state_ != State::Unknown && !isBusy(); }
    // setProfile(id) would start a change: `id` is a profile ID other than profile().
    bool canSetProfile(const QString &id) const;

    // Turns it off when isOn(), on otherwise. While the state is unknown, waits for it.
    void toggle();
    void setProfile(const QString &id); // ignored unless canSetProfile(id)

    static bool isProfileId(const QString &id);

    // "NextDNS is on" and the like, for the tray and the window.
    static QString stateText(State state);
    // What toggle() does while isOn() is `on`: "Turn Off" or "Turn On".
    static QString toggleText(bool on);

Q_SIGNALS:
    void changed(); // state(), profile() or isBusy()
    // Not emitted when the authentication prompt is dismissed.
    void failed(nextray::NextDns::Operation operation, const QString &error);

private:
    Q_INVOKABLE void onPropertiesChanged(const QString &interface, const QVariantMap &properties, const QStringList &invalidated);
    void refresh();
    void applyProperties(const QVariantMap &properties);
    bool readProfile();
    void runHelper(Operation operation, const QStringList &arguments);

    State state_ = State::Unknown;
    QString loadState_;
    QString activeState_;
    QString profile_;
    QProcess *helper_ = nullptr;
    bool togglePending_ = false; // toggle() was called before systemd told the state
};

} // namespace nextray
