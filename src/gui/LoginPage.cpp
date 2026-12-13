#include "LoginPage.h"

#include <QButtonGroup>
#include <QCheckBox>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "GuiUtil.h"

using namespace gui;

namespace {

// For each role: the ID field's label and placeholder, and a sample account.
struct RoleText {
    const char* field;
    const char* placeholder;
    const char* sampleId;
    const char* samplePassword;
    const char* sampleName;
};

const RoleText ROLE_TEXT[] = {
    {"Registration number", "e.g. 2024101", "2024101", "student123", "Ali Raza, a student"},
    {"Username", "e.g. dr.ayesha", "dr.ayesha", "faculty123", "Dr. Ayesha Malik, a teacher"},
    {"Username", "e.g. admin", "admin", "admin123", "the administrator"},
};

QLabel* boldLabel(const QString& text) {
    QLabel* label = new QLabel(text);
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    return label;
}

}  // namespace

LoginPage::LoginPage(const QString& summary, QWidget* parent) : QWidget(parent) {
    QLabel* title = new QLabel("Course Registration & Prerequisite Planner");
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    QLabel* subtitle = makeMuted("CS-214 Data Structures & Algorithms - Semester Project");
    subtitle->setAlignment(Qt::AlignCenter);

    // The login card.
    QLabel* cardTitle = makeTitle("Log in");
    QLabel* cardText = makeMuted("Choose who you are, then enter your ID and your password.");

    roleGroup = new QButtonGroup(this);
    QHBoxLayout* roleRow = new QHBoxLayout;
    roleRow->setSpacing(6);
    const char* const roles[] = {"Student", "Faculty", "Admin"};
    for (int i = 0; i < 3; i++) {
        QPushButton* button = makeButton(roles[i], "segment");
        button->setCheckable(true);
        roleGroup->addButton(button, i);
        roleRow->addWidget(button);
    }
    roleGroup->button(0)->setChecked(true);

    idLabel = boldLabel("");
    idField = new QLineEdit;

    passwordField = new QLineEdit;
    passwordField->setEchoMode(QLineEdit::Password);
    passwordField->setPlaceholderText("Your password");
    showPassword = new QCheckBox("Show password");
    showPassword->setCursor(Qt::PointingHandCursor);

    errorLabel = makeMessage();
    errorLabel->hide();

    QPushButton* loginButton = makeButton("Log in", "primary");
    loginButton->setMinimumHeight(36);

    sampleLabel = makeMuted();
    sampleLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);

    QVBoxLayout* cardLayout = new QVBoxLayout;
    cardLayout->setContentsMargins(28, 24, 28, 24);
    cardLayout->setSpacing(8);
    cardLayout->addWidget(cardTitle);
    cardLayout->addWidget(cardText);
    cardLayout->addSpacing(8);
    cardLayout->addWidget(boldLabel("I am a"));
    cardLayout->addLayout(roleRow);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(idLabel);
    cardLayout->addWidget(idField);
    cardLayout->addSpacing(4);
    cardLayout->addWidget(boldLabel("Password"));
    cardLayout->addWidget(passwordField);
    cardLayout->addWidget(showPassword);
    cardLayout->addWidget(errorLabel);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(loginButton);
    cardLayout->addWidget(sampleLabel);

    QFrame* card = makeCard(cardLayout);
    card->setFixedWidth(420);

    summaryLabel = makeMuted(summary);
    summaryLabel->setAlignment(Qt::AlignCenter);

    // Centred with stretches, not an alignment flag: with an alignment flag
    // the layout ignores the height that word-wrapped labels need.
    QHBoxLayout* cardRow = new QHBoxLayout;
    cardRow->addStretch();
    cardRow->addWidget(card);
    cardRow->addStretch();

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(20);
    layout->addLayout(cardRow);
    layout->addSpacing(12);
    layout->addWidget(summaryLabel);
    layout->addStretch();

    connect(roleGroup, &QButtonGroup::idClicked, this, [this] { updateForRole(); });
    connect(loginButton, &QPushButton::clicked, this, [this] { submit(); });
    // Enter in the ID field goes on to the password; Enter there logs in.
    connect(idField, &QLineEdit::returnPressed, this, [this] {
        if (passwordField->text().isEmpty()) {
            passwordField->setFocus();
        } else {
            submit();
        }
    });
    connect(passwordField, &QLineEdit::returnPressed, this, [this] { submit(); });
    connect(showPassword, &QCheckBox::toggled, this, [this](bool show) {
        passwordField->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(sampleLabel, &QLabel::linkActivated, this, [this] {
        idField->setText(ROLE_TEXT[role()].sampleId);
        passwordField->setText(ROLE_TEXT[role()].samplePassword);
        errorLabel->hide();
        passwordField->setFocus();
    });
    updateForRole();
}

int LoginPage::role() const { return roleGroup->checkedId() < 0 ? 0 : roleGroup->checkedId(); }

void LoginPage::updateForRole() {
    const RoleText& text = ROLE_TEXT[role()];
    idLabel->setText(text.field);
    idField->setPlaceholderText(text.placeholder);
    sampleLabel->setText(QString("Sample account: <a href='fill'>%1 / %2</a> (%3). Click it to "
                                 "fill both fields.")
                             .arg(text.sampleId, text.samplePassword, text.sampleName));
    errorLabel->hide();
    idField->setFocus();
}

void LoginPage::submit() {
    errorLabel->hide();
    QString id = idField->text().trimmed();
    if (id.isEmpty()) {
        showError(role() == 0 ? "Enter your registration number." : "Enter your username.");
        idField->setFocus();
        return;
    }
    if (passwordField->text().isEmpty()) {
        showError("Enter your password.");
        return;
    }
    emit loginRequested(role(), id, passwordField->text());
}

void LoginPage::reset() {
    idField->clear();
    passwordField->clear();
    showPassword->setChecked(false);
    errorLabel->hide();
    idField->setFocus();
}

// The ID stays so a mistyped password can just be typed again.
void LoginPage::showError(const QString& message) {
    setMessage(errorLabel, message, Tone::Bad);
    errorLabel->show();
    passwordField->clear();
    passwordField->setFocus();
}

void LoginPage::setSummary(const QString& summary) { summaryLabel->setText(summary); }
