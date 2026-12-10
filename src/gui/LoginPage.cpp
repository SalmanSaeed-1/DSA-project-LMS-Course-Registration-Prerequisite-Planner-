#include "LoginPage.h"

#include <QButtonGroup>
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

// For each role: the field's label, its placeholder and a sample account.
struct RoleText {
    const char* field;
    const char* placeholder;
    const char* sample;
    const char* sampleName;
};

const RoleText ROLE_TEXT[] = {
    {"Registration number", "e.g. 2024101", "2024101", "Ali Raza, a student"},
    {"Username", "e.g. dr.ayesha", "dr.ayesha", "Dr. Ayesha Malik, a teacher"},
    {"Username", "e.g. admin", "admin", "the administrator"},
};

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
    QLabel* cardText = makeMuted("Choose who you are, then enter your ID. "
                                 "There are no passwords in this project.");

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

    idLabel = new QLabel;
    QFont boldFont = idLabel->font();
    boldFont.setBold(true);
    idLabel->setFont(boldFont);
    QLabel* roleLabel = new QLabel("I am a");
    roleLabel->setFont(boldFont);

    idField = new QLineEdit;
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
    cardLayout->addWidget(roleLabel);
    cardLayout->addLayout(roleRow);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(idLabel);
    cardLayout->addWidget(idField);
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
    connect(idField, &QLineEdit::returnPressed, this, [this] { submit(); });
    connect(sampleLabel, &QLabel::linkActivated, this, [this] {
        idField->setText(ROLE_TEXT[role()].sample);
        idField->setFocus();
    });
    updateForRole();
}

int LoginPage::role() const { return roleGroup->checkedId() < 0 ? 0 : roleGroup->checkedId(); }

void LoginPage::updateForRole() {
    const RoleText& text = ROLE_TEXT[role()];
    idLabel->setText(text.field);
    idField->setPlaceholderText(text.placeholder);
    sampleLabel->setText(QString("Sample account: <a href='fill'>%1</a> (%2). Click it to fill "
                                 "the field.")
                             .arg(text.sample, text.sampleName));
    errorLabel->hide();
    idField->setFocus();
}

void LoginPage::submit() {
    errorLabel->hide();
    QString id = idField->text().trimmed();
    if (id.isEmpty()) {
        showError(role() == 0 ? "Enter your registration number." : "Enter your username.");
        return;
    }
    emit loginRequested(role(), id);
}

void LoginPage::reset() {
    idField->clear();
    errorLabel->hide();
    idField->setFocus();
}

void LoginPage::showError(const QString& message) {
    setMessage(errorLabel, message, Tone::Bad);
    errorLabel->show();
}

void LoginPage::setSummary(const QString& summary) { summaryLabel->setText(summary); }
