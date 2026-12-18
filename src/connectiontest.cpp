#include "connectiontest.h"

#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>

#include <chrono>

namespace nextray {
namespace {

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

TestResult parse(const QByteArray &body)
{
    TestResult result;
    QJsonParseError error{};
    const QJsonObject json = QJsonDocument::fromJson(body, &error).object();
    if (error.error != QJsonParseError::NoError || json.isEmpty()) {
        result.error = ConnectionTest::tr("test.nextdns.io sent an unexpected answer.");
        return result;
    }
    // test.nextdns.io's own verdict: "ok", or "unconfigured" when NextDNS is not in use.
    result.usingNextDns = json.value("status"_L1).toString() == "ok"_L1;
    result.protocol = json.value("protocol"_L1).toString();
    result.server = json.value("server"_L1).toString();
    return result;
}

} // namespace

QString TestResult::summary() const
{
    if (!error.isEmpty())
        return ConnectionTest::tr("Test failed: %1").arg(error);
    const QString time = ConnectionTest::tr("%1 ms").arg(milliseconds);
    if (!usingNextDns)
        return ConnectionTest::tr("Not using NextDNS · %1").arg(time);
    QStringList parts{ConnectionTest::tr("Using NextDNS")};
    if (!protocol.isEmpty())
        parts << protocol;
    if (!server.isEmpty())
        parts << server;
    parts << time;
    return parts.join(u" · "_s);
}

QString TestResult::iconName() const
{
    return !error.isEmpty() ? u"dialog-error"_s : usingNextDns ? u"dialog-ok"_s : u"dialog-warning"_s;
}

ConnectionTest::ConnectionTest(QObject *parent) : QObject(parent) {}

void ConnectionTest::start()
{
    if (network_)
        return;
    network_ = new QNetworkAccessManager(this);
    QNetworkRequest request(QUrl(u"https://test.nextdns.io/"_s));
    request.setTransferTimeout(10s);
    request.setRawHeader("Accept", "application/json");
    QElapsedTimer timer;
    timer.start();
    QNetworkReply *reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, timer] {
        TestResult result;
        if (reply->error() != QNetworkReply::NoError)
            result.error = reply->errorString();
        else
            result = parse(reply->readAll());
        result.milliseconds = timer.elapsed();
        reply->deleteLater();
        network_->deleteLater();
        network_ = nullptr;
        Q_EMIT finished(result);
    });
    Q_EMIT started();
}

} // namespace nextray
