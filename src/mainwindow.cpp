#include "mainwindow.h"

#include "connectiontest.h"
#include "helperprotocol.h"
#include "icons.h"
#include "nextdns.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

namespace nextray {
namespace {

using namespace Qt::StringLiterals;

constexpr int kStateIconSize = 40;
constexpr int kTestIconSize = 16;
constexpr int kValueColumnChars = 40; // width of the profile field and the test result, in average characters

} // namespace

MainWindow::MainWindow(const NextDns *nextDns, const Settings &settings, QWidget *parent)
    : QWidget(parent)
    , nextDns_(nextDns)
    , settings_(settings)
    , icon_(new QLabel)
    , title_(new QLabel)
    , detail_(new QLabel)
    , toggle_(new QPushButton)
    , profile_(new QLineEdit)
    , apply_(new QPushButton(QIcon::fromTheme(u"dialog-ok-apply"_s), tr("Apply")))
    , testIcon_(new QLabel)
    , testResult_(new QLabel)
    , test_(new QPushButton(QIcon::fromTheme(u"network-connect"_s), tr("Test")))
    , startAtLogin_(new QCheckBox(tr("Start at login")))
    , notifications_(new QCheckBox(tr("Notifications")))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(QGuiApplication::applicationDisplayName());

    // Header: state icon, state and detail, on/off button.
    QFont titleFont = title_->font();
    titleFont.setPointSizeF(titleFont.pointSizeF() * 1.2);
    titleFont.setBold(true);
    title_->setFont(titleFont);
    detail_->setForegroundRole(QPalette::PlaceholderText);
    toggle_->setMinimumWidth(toggle_->fontMetrics().horizontalAdvance(tr("Turn Off")) * 2);
    auto *text = new QVBoxLayout;
    text->setSpacing(0);
    text->addWidget(title_);
    text->addWidget(detail_);
    auto *header = new QHBoxLayout;
    header->addWidget(icon_);
    header->addLayout(text, 1);
    header->addWidget(toggle_);

    // Profile and test rows share their columns: label, value, button.
    profile_->setPlaceholderText(tr("Profile ID from my.nextdns.io"));
    profile_->setToolTip(tr("Your profile ID, found on my.nextdns.io in the Setup tab, such as abc123"));
    profile_->setValidator(new QRegularExpressionValidator(QRegularExpression(u"[0-9A-Za-z]{0,32}"_s), profile_));
    const int valueWidth = fontMetrics().averageCharWidth() * kValueColumnChars;
    profile_->setMinimumWidth(valueWidth);
    testIcon_->setFixedSize(kTestIconSize, kTestIconSize);
    testIcon_->hide();
    // Its text never sets the window's width: a long result is elided to the space it gets.
    testResult_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    testResult_->setMinimumWidth(valueWidth / 2);
    auto *result = new QHBoxLayout;
    result->addWidget(testIcon_);
    result->addWidget(testResult_, 1);
    for (QPushButton *button : {apply_, test_})
        button->setMinimumWidth(toggle_->minimumWidth());
    auto *grid = new QGridLayout;
    grid->addWidget(new QLabel(tr("Profile")), 0, 0);
    grid->addWidget(profile_, 0, 1);
    grid->addWidget(apply_, 0, 2);
    grid->addWidget(new QLabel(tr("Test")), 1, 0);
    grid->addLayout(result, 1, 1);
    grid->addWidget(test_, 1, 2);
    grid->setColumnStretch(1, 1);

    startAtLogin_->setToolTip(tr("Start Nextray in the system tray when you log in"));
    notifications_->setToolTip(tr("Notify when NextDNS is turned on or off, or its profile changes"));
    auto *options = new QHBoxLayout;
    options->addWidget(startAtLogin_);
    options->addWidget(notifications_);
    options->addStretch();

    auto *root = new QVBoxLayout(this);
    root->addLayout(header);
    root->addSpacing(root->spacing());
    root->addLayout(grid);
    root->addLayout(options);
    // Any height beyond what the rows need, such as a size a window manager restores, goes below them.
    root->addStretch();

    connect(toggle_, &QPushButton::clicked, this, &MainWindow::toggleRequested);
    connect(profile_, &QLineEdit::textEdited, this, &MainWindow::updateApply);
    connect(profile_, &QLineEdit::returnPressed, this, &MainWindow::applyProfile);
    connect(apply_, &QPushButton::clicked, this, &MainWindow::applyProfile);
    connect(test_, &QPushButton::clicked, this, &MainWindow::testRequested);
    connect(startAtLogin_, &QCheckBox::toggled, this, [this](bool checked) {
        Settings settings = settings_;
        settings.startAtLogin = checked;
        Q_EMIT settingsEdited(settings);
    });
    connect(notifications_, &QCheckBox::toggled, this, [this](bool checked) {
        Settings settings = settings_;
        settings.notifications = checked;
        Q_EMIT settingsEdited(settings);
    });

    showTestText(tr("Not run yet"));
    refresh();
}

void MainWindow::refresh()
{
    const NextDns::State state = nextDns_->state();
    const QString &active = nextDns_->profile();

    icon_->setPixmap(stateIcon(nextDns_->isOn()).pixmap(kStateIconSize, kStateIconSize));
    title_->setText(NextDns::stateText(state));
    QString detail;
    switch (state) {
    case NextDns::State::Unknown:
        detail = tr("Waiting for systemd…");
        break;
    case NextDns::State::NotInstalled:
        detail = tr("Turning it on installs the nextdns service");
        break;
    case NextDns::State::Off:
        detail = tr("DNS queries don't go through NextDNS");
        break;
    case NextDns::State::Starting:
    case NextDns::State::Stopping:
        detail = tr("Waiting for the nextdns service…");
        break;
    case NextDns::State::On:
        detail = active.isEmpty() ? tr("No profile set") : tr("Profile %1").arg(active);
        break;
    case NextDns::State::Failed:
        detail = tr("See journalctl -u nextdns");
        break;
    }
    if (nextDns_->isBusy())
        detail = tr("Applying changes…");
    detail_->setText(detail);
    toggle_->setText(nextDns_->isOn() ? tr("Turn Off") : tr("Turn On"));
    toggle_->setEnabled(state != NextDns::State::Unknown && !nextDns_->isBusy());

    // Unless the user is typing a new one, the field shows the profile in use.
    if (!profile_->isModified() && profile_->text() != active)
        profile_->setText(active);
    updateApply();

    if (startAtLogin_->isChecked() != settings_.startAtLogin) {
        const QSignalBlocker block(startAtLogin_);
        startAtLogin_->setChecked(settings_.startAtLogin);
    }
    if (notifications_->isChecked() != settings_.notifications) {
        const QSignalBlocker block(notifications_);
        notifications_->setChecked(settings_.notifications);
    }
}

void MainWindow::testStarted()
{
    test_->setEnabled(false);
    testIcon_->hide();
    showTestText(tr("Testing…"));
}

void MainWindow::showTestResult(const TestResult &result)
{
    test_->setEnabled(true);
    const QString icon = !result.error.isEmpty() ? u"dialog-error"_s : result.usingNextDns ? u"dialog-ok"_s : u"dialog-warning"_s;
    testIcon_->setPixmap(QIcon::fromTheme(icon).pixmap(kTestIconSize, kTestIconSize));
    testIcon_->show();
    showTestText(result.summary());
}

void MainWindow::showTestText(const QString &text)
{
    testText_ = text;
    elideTestText();
}

void MainWindow::elideTestText()
{
    const QString elided = testResult_->fontMetrics().elidedText(testText_, Qt::ElideRight, testResult_->width());
    testResult_->setText(elided);
    testResult_->setToolTip(elided == testText_ ? QString() : testText_);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    elideTestText(); // the layout has already given testResult_ its new width
}

void MainWindow::updateApply()
{
    const QString id = profile_->text();
    const bool ready = nextDns_->state() != NextDns::State::Unknown && !nextDns_->isBusy();
    apply_->setEnabled(ready && helper::isProfileId(id.toStdString()) && id != nextDns_->profile());
}

void MainWindow::applyProfile()
{
    if (!apply_->isEnabled())
        return;
    // Not edited any more: the field follows the configuration again, showing the new profile or, if setting it
    // failed, the old one.
    profile_->setModified(false);
    Q_EMIT profileRequested(profile_->text());
}

} // namespace nextray
