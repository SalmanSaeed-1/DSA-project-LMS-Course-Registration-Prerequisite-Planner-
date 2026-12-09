#include "LoginPage.h"

#include <QComboBox>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginPage::LoginPage(const QString& summary, QWidget* parent) : QWidget(parent) {
    QLabel* title = new QLabel("Course Registration & Prerequisite Planner");
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    QLabel* subtitle = new QLabel("CS-214 Data Structures & Algorithms - Semester Project");
    subtitle->setAlignment(Qt::AlignCenter);

    roleBox = new QComboBox;
    roleBox->addItem("Student");
    roleBox->addItem("Faculty");
    roleBox->addItem("Admin");

    idLabel = new QLabel;
    idField = new QLineEdit;
    idField->setMinimumWidth(220);

    QPushButton* loginButton = new QPushButton("Log in");
    loginButton->setDefault(true);

    errorLabel = new QLabel;
    errorLabel->setStyleSheet("color: #c62828;");
    errorLabel->setWordWrap(true);

    QFormLayout* form = new QFormLayout;
    form->addRow("Log in as", roleBox);
    form->addRow(idLabel, idField);
    form->addRow(QString(), loginButton);
    form->addRow(QString(), errorLabel);

    QFrame* box = new QFrame;
    box->setFrameShape(QFrame::StyledPanel);
    box->setLayout(form);
    box->setMaximumWidth(460);

    QLabel* hint = new QLabel("Sample accounts: student 2024101, faculty dr.ayesha, admin admin");
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("color: gray;");

    summaryLabel = new QLabel(summary);
    summaryLabel->setAlignment(Qt::AlignCenter);
    summaryLabel->setStyleSheet("color: gray;");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addStretch();
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(24);
    layout->addWidget(box, 0, Qt::AlignHCenter);
    layout->addSpacing(12);
    layout->addWidget(hint);
    layout->addWidget(summaryLabel);
    layout->addStretch();

    connect(roleBox, &QComboBox::currentIndexChanged, this, [this] { updateFieldLabel(); });
    connect(loginButton, &QPushButton::clicked, this, [this] { submit(); });
    connect(idField, &QLineEdit::returnPressed, this, [this] { submit(); });
    updateFieldLabel();
}

void LoginPage::updateFieldLabel() {
    bool student = roleBox->currentIndex() == 0;
    idLabel->setText(student ? "Registration number" : "Username");
    idField->setPlaceholderText(student ? "e.g. 2024101" : "e.g. dr.ayesha");
    errorLabel->clear();
}

void LoginPage::submit() {
    errorLabel->clear();
    QString id = idField->text().trimmed();
    if (id.isEmpty()) {
        showError(roleBox->currentIndex() == 0 ? "Enter your registration number."
                                                : "Enter your username.");
        return;
    }
    emit loginRequested(roleBox->currentIndex(), id);
}

void LoginPage::reset() {
    idField->clear();
    errorLabel->clear();
    idField->setFocus();
}

void LoginPage::showError(const QString& message) { errorLabel->setText(message); }

void LoginPage::setSummary(const QString& summary) { summaryLabel->setText(summary); }
