#pragma once

#include "settings.h"

#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace nextray {

class NextDns;
struct TestResult;

// Turns NextDNS on or off, sets its profile, runs the connection test and holds the options. It shows the state of
// `nextDns` and `settings` and asks App for every change; App calls refresh() when either changes. Deleted when
// closed, so an idle tray app keeps no widgets around.
class MainWindow final : public QWidget {
    Q_OBJECT

public:
    MainWindow(const NextDns *nextDns, const Settings &settings, QWidget *parent = nullptr);

    void refresh();
    void testStarted();
    void showTestResult(const TestResult &result);

Q_SIGNALS:
    void toggleRequested();
    void profileRequested(const QString &id);
    void testRequested();
    void settingsEdited(const nextray::Settings &settings);

private:
    void updateApply();
    void applyProfile();
    void showTestText(const QString &text);
    void elideTestText();
    void resizeEvent(QResizeEvent *event) override;

    const NextDns *nextDns_;
    const Settings &settings_;

    QLabel *icon_;
    QLabel *title_;
    QLabel *detail_;
    QPushButton *toggle_;
    QLineEdit *profile_;
    QPushButton *apply_;
    QLabel *testIcon_;
    QLabel *testResult_;
    QPushButton *test_;
    QCheckBox *startAtLogin_;
    QCheckBox *notifications_;
    QString testText_; // in full; testResult_ shows it elided to its width
};

} // namespace nextray
