#pragma once

#include <QObject>

#include <map>

namespace nextray {

// Desktop notifications over org.freedesktop.Notifications. Each kind replaces its previous notification, so quick
// changes leave one up to date notification instead of a stack.
class Notifier final : public QObject {
    Q_OBJECT

public:
    enum class Kind { State, Test, Error };

    explicit Notifier(QObject *parent = nullptr);

    void notify(Kind kind, const QString &summary, const QString &body, const QString &icon = {});
    void error(const QString &summary, const QString &body); // also logged

private:
    std::map<Kind, uint> ids_; // the last notification of each kind, for replaces_id
};

} // namespace nextray
