#pragma once

#include <QObject>
#include <QString>

class QNetworkAccessManager;

namespace nextray {

struct TestResult {
    QString error; // the test could not be run; nothing below is set
    bool usingNextDns = false;
    QString status; // test.nextdns.io's own verdict: "ok", or "unconfigured" when NextDNS is not in use
    QString protocol; // between this computer and NextDNS: DOH, DOT, DOQ, UDP...
    QString server; // the NextDNS server that answered, like anexia-lis-1
    qint64 milliseconds = 0;

    QString summary() const; // one line for the window and notifications
};

// Asks https://test.nextdns.io whether DNS queries go through NextDNS. It redirects to a random subdomain, so the answer
// comes from a fresh lookup, never from a cache.
class ConnectionTest final : public QObject {
    Q_OBJECT

public:
    explicit ConnectionTest(QObject *parent = nullptr);

    bool isRunning() const { return network_ != nullptr; }
    void start(); // ignored while running

Q_SIGNALS:
    void started();
    void finished(const nextray::TestResult &result);

private:
    QNetworkAccessManager *network_ = nullptr; // only while a test runs, so an idle app keeps no TLS state
};

} // namespace nextray
