#include "nextdns.h"

#include "helperprotocol.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>

#include <string_view>

namespace nextray {
namespace {

using namespace Qt::StringLiterals;

const auto kSystemd = u"org.freedesktop.systemd1"_s;
const auto kManagerPath = u"/org/freedesktop/systemd1"_s;
const auto kManager = u"org.freedesktop.systemd1.Manager"_s;
const auto kUnitPath = u"/org/freedesktop/systemd1/unit/nextdns_2eservice"_s; // nextdns.service, bus-escaped
const auto kUnit = u"org.freedesktop.systemd1.Unit"_s;
const auto kProperties = u"org.freedesktop.DBus.Properties"_s;

constexpr int kPkexecRefused = 126; // pkexec: the authentication was refused or dismissed

QString helperArgument(std::string_view text)
{
    return QString::fromLatin1(text.data(), static_cast<qsizetype>(text.size()));
}

// The default profile in nextdns' `key value` configuration lines: the `profile` without a `<condition>=`. `config` is
// its deprecated name.
QString defaultProfile(QByteArrayView config)
{
    QString profile;
    while (!config.isEmpty()) {
        const qsizetype end = config.indexOf('\n');
        const QByteArrayView line = (end < 0 ? config : config.first(end)).trimmed();
        config = end < 0 ? QByteArrayView() : config.sliced(end + 1);
        const qsizetype space = line.indexOf(' ');
        if (space < 0)
            continue;
        const QByteArrayView key = line.first(space);
        if (key != "profile" && key != "config")
            continue;
        QByteArrayView value = line.sliced(space + 1).trimmed();
        if (const qsizetype comment = value.indexOf('#'); comment >= 0)
            value = value.first(comment).trimmed();
        if (helper::isProfileId(std::string_view(value.data(), static_cast<size_t>(value.size()))))
            profile = QString::fromLatin1(value);
    }
    return profile;
}

} // namespace

NextDns::NextDns(QObject *parent) : QObject(parent)
{
    readProfile();
    QDBusConnection bus = QDBusConnection::systemBus();
    if (!bus.isConnected()) {
        qWarning() << "nextray: no D-Bus system bus, the state of NextDNS is unknown";
        return;
    }
    // systemd only sends unit signals while some client is subscribed; it unsubscribes us when we disconnect.
    bus.asyncCall(QDBusMessage::createMethodCall(kSystemd, kManagerPath, kManager, u"Subscribe"_s));
    bus.connect(kSystemd, kUnitPath, kProperties, u"PropertiesChanged"_s, this,
                SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    refresh();
}

void NextDns::turnOn()
{
    runHelper(Operation::TurnOn, {helperArgument(helper::kOn)});
}

void NextDns::turnOff()
{
    runHelper(Operation::TurnOff, {helperArgument(helper::kOff)});
}

void NextDns::setProfile(const QString &id)
{
    if (!helper::isProfileId(id.toStdString()) || id == profile_)
        return;
    runHelper(Operation::SetProfile, {helperArgument(helper::kProfile), id});
}

QString NextDns::stateText(State state)
{
    switch (state) {
    case State::Unknown:
        return tr("NextDNS state unknown");
    case State::NotInstalled:
        return tr("NextDNS is not set up");
    case State::Off:
        return tr("NextDNS is off");
    case State::Starting:
        return tr("NextDNS is starting");
    case State::On:
        return tr("NextDNS is on");
    case State::Stopping:
        return tr("NextDNS is stopping");
    case State::Failed:
        return tr("NextDNS has failed");
    }
    return {};
}

void NextDns::onPropertiesChanged(const QString &interface, const QVariantMap &properties, const QStringList &invalidated)
{
    if (interface != kUnit)
        return;
    if (invalidated.contains(u"LoadState"_s) || invalidated.contains(u"ActiveState"_s))
        refresh();
    else
        applyProperties(properties);
}

void NextDns::refresh()
{
    // Reading a unit's properties loads it, so this also works after nextdns.service was installed or removed.
    QDBusMessage message = QDBusMessage::createMethodCall(kSystemd, kUnitPath, kProperties, u"GetAll"_s);
    message << kUnit;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        if (reply.isError()) {
            qWarning().noquote() << "nextray: cannot read the state of nextdns.service:" << reply.error().message();
            return;
        }
        applyProperties(reply.value());
    });
}

void NextDns::applyProperties(const QVariantMap &properties)
{
    const QString previousActiveState = activeState_;
    if (const auto it = properties.find(u"LoadState"_s); it != properties.end())
        loadState_ = it->toString();
    if (const auto it = properties.find(u"ActiveState"_s); it != properties.end())
        activeState_ = it->toString();

    State state = State::Unknown;
    if (loadState_ == "not-found"_L1)
        state = State::NotInstalled;
    else if (activeState_ == "active"_L1 || activeState_ == "reloading"_L1 || activeState_ == "refreshing"_L1)
        state = State::On;
    else if (activeState_ == "activating"_L1)
        state = State::Starting;
    else if (activeState_ == "deactivating"_L1)
        state = State::Stopping;
    else if (activeState_ == "failed"_L1)
        state = State::Failed;
    else if (!activeState_.isEmpty())
        state = State::Off;

    // nextdns reads its configuration as it starts; something else may have changed the profile meanwhile.
    const bool profileChanged = activeState_ != previousActiveState && state == State::On && readProfile();
    if (state != state_ || profileChanged) {
        state_ = state;
        Q_EMIT changed();
    }
}

bool NextDns::readProfile()
{
    QFile file(QStringLiteral(NEXTRAY_CONFIG));
    const QString profile = file.open(QIODevice::ReadOnly) ? defaultProfile(file.readAll()) : QString();
    if (profile == profile_)
        return false;
    profile_ = profile;
    return true;
}

void NextDns::runHelper(Operation operation, const QStringList &arguments)
{
    if (helper_)
        return;
    static const QString pkexec = QStandardPaths::findExecutable(u"pkexec"_s);
    if (pkexec.isEmpty()) {
        Q_EMIT failed(operation, tr("pkexec was not found. Install polkit."));
        return;
    }
    helper_ = new QProcess(this);
    helper_->setProcessChannelMode(QProcess::MergedChannels);
    auto done = [this, operation](const QString &error) {
        helper_->deleteLater();
        helper_ = nullptr;
        // The helper waited for systemd's jobs; the unit's state may have moved on without a signal for the last step.
        readProfile();
        refresh();
        Q_EMIT changed();
        if (!error.isEmpty())
            Q_EMIT failed(operation, error);
    };
    connect(helper_, &QProcess::finished, this, [this, done](int exitCode, QProcess::ExitStatus status) {
        const QString output = QString::fromLocal8Bit(helper_->readAll()).trimmed();
        if (status == QProcess::NormalExit && (exitCode == 0 || exitCode == kPkexecRefused))
            done({});
        else if (!output.isEmpty())
            done(output);
        else
            done(tr("nextray-helper failed with exit code %1.").arg(exitCode));
    });
    connect(helper_, &QProcess::errorOccurred, this, [this, done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            done(helper_->errorString());
    });
    helper_->start(pkexec, QStringList{QStringLiteral(NEXTRAY_HELPER_PATH)} + arguments);
    Q_EMIT changed();
}

} // namespace nextray
