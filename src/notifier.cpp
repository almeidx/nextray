#include "notifier.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include <QGuiApplication>

namespace nextray {
namespace {

using namespace Qt::StringLiterals;

const auto kService = u"org.freedesktop.Notifications"_s;
const auto kPath = u"/org/freedesktop/Notifications"_s;

} // namespace

Notifier::Notifier(QObject *parent) : QObject(parent) {}

void Notifier::notify(Kind kind, const QString &summary, const QString &body, const QString &icon)
{
    const auto index = static_cast<size_t>(kind);
    QDBusMessage message = QDBusMessage::createMethodCall(kService, kPath, kService, u"Notify"_s);
    const QString desktopFile = QGuiApplication::desktopFileName();
    const QVariantMap hints{{u"desktop-entry"_s, desktopFile}};
    message << QGuiApplication::applicationDisplayName() << ids_[index] << (icon.isEmpty() ? desktopFile : icon) << summary << body
            << QStringList() << hints << -1;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, index](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        if (const QDBusPendingReply<uint> reply = *watcher; !reply.isError())
            ids_[index] = reply.value();
    });
}

void Notifier::error(const QString &summary, const QString &body)
{
    // Also in the journal: notifications may be off or gone.
    qWarning().noquote() << summary + u": "_s + body;
    notify(Kind::Error, summary, body, u"dialog-error"_s);
}

} // namespace nextray
