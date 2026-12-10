#include "MainWindow.h"

#include <QCloseEvent>
#include <QFont>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

#include "AdminPage.h"
#include "FacultyPage.h"
#include "GuiUtil.h"
#include "LoginPage.h"
#include "StudentPage.h"
#include "core/DataStore.h"
#include "core/University.h"

MainWindow::MainWindow(University& university, const QString& dataFolder, QWidget* parent)
    : QMainWindow(parent), university(university), dataFolder(dataFolder) {
    setWindowTitle("LMS - Course Registration & Prerequisite Planner");

    // 1150 x 720, but never bigger than the free part of the screen (the
    // taskbar is left out), and centred on it. 40 is room for the title bar.
    const QRect free = QGuiApplication::primaryScreen()->availableGeometry();
    const int width = qMin(1150, free.width() - 20);
    const int height = qMin(720, free.height() - 60);
    resize(width, height);
    move(free.x() + (free.width() - width) / 2,
         free.y() + qMax(0, (free.height() - height - 40) / 2));

    // Top bar: the program's name, and after login who is logged in, their
    // role and the logout button.
    QFrame* topBar = new QFrame;
    topBar->setObjectName("banner");
    QLabel* appName = new QLabel("LMS  |  Course Registration & Prerequisite Planner");
    QFont appFont = appName->font();
    appFont.setBold(true);
    appFont.setPointSize(appFont.pointSize() + 2);
    appName->setFont(appFont);

    userLabel = new QLabel;
    QFont userFont = userLabel->font();
    userFont.setBold(true);
    userLabel->setFont(userFont);
    roleLabel = new QLabel;
    roleLabel->setObjectName("roleChip");
    QPushButton* logoutButton = gui::makeButton("Save and log out");
    logoutButton->setToolTip("Saves all changes to the data files and goes back to the login page");

    userBox = new QWidget;
    QHBoxLayout* userLayout = new QHBoxLayout(userBox);
    userLayout->setContentsMargins(0, 0, 0, 0);
    userLayout->setSpacing(10);
    userLayout->addWidget(userLabel);
    userLayout->addWidget(roleLabel);
    userLayout->addSpacing(8);
    userLayout->addWidget(logoutButton);
    userBox->hide();

    QHBoxLayout* barLayout = new QHBoxLayout(topBar);
    barLayout->setContentsMargins(16, 10, 16, 10);
    barLayout->addWidget(appName);
    barLayout->addStretch();
    barLayout->addWidget(userBox);

    loginPage = new LoginPage(summaryText());
    pages = new QStackedWidget;
    pages->addWidget(loginPage);

    QWidget* central = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(topBar);
    layout->addWidget(pages, 1);
    setCentralWidget(central);

    statusBar()->showMessage("Data folder: " + dataFolder);

    connect(loginPage, &LoginPage::loginRequested, this,
            [this](int role, const QString& id) { login(role, id); });
    connect(logoutButton, &QPushButton::clicked, this, [this] { logout(); });
}

QString MainWindow::summaryText() const {
    return QString("Data: %1 courses, %2 prerequisites, %3 students, %4 faculty")
        .arg(university.courseCount())
        .arg(university.prerequisites().getEdgeCount())
        .arg(university.students().size())
        .arg(university.countUsers(Role::Faculty));
}

void MainWindow::login(int role, const QString& id) {
    std::string key = gui::ss(id);
    if (role == 0) {
        Student* student = university.findStudent(key);   // hash map lookup
        if (student == nullptr) {
            loginPage->showError("No student with registration number " + id + ".");
            return;
        }
        openUserPage(new StudentPage(university, *student, dataFolder + "/exports"),
                     gui::qs(student->name + "  (" + student->regNo + ")"), "Student");
        return;
    }

    User* user = university.findUser(key);   // hash map lookup
    Role wanted = role == 1 ? Role::Faculty : Role::Admin;
    if (user == nullptr || user->role != wanted) {
        loginPage->showError(QString("No %1 account with username %2.")
                                 .arg(role == 1 ? "faculty" : "admin", id));
        return;
    }
    if (wanted == Role::Faculty) {
        openUserPage(new FacultyPage(university, *user), gui::qs(user->name), "Faculty");
    } else {
        openUserPage(new AdminPage(university), gui::qs(user->name), "Admin");
    }
}

void MainWindow::openUserPage(QWidget* page, const QString& name, const QString& role) {
    userPage = page;
    pages->addWidget(page);
    pages->setCurrentWidget(page);
    userLabel->setText(name);
    roleLabel->setText(role);
    userBox->show();
}

void MainWindow::logout() {
    if (userPage == nullptr) {
        return;
    }
    if (!saveData()) {
        return;   // stay logged in so nothing is lost
    }
    pages->removeWidget(userPage);
    userPage->deleteLater();
    userPage = nullptr;
    userBox->hide();
    loginPage->setSummary(summaryText());
    loginPage->reset();
    pages->setCurrentWidget(loginPage);
    statusBar()->showMessage("Saved to " + dataFolder, 5000);
}

bool MainWindow::saveData() {
    std::string error;
    if (DataStore::save(university, gui::ss(dataFolder), error)) {
        return true;
    }
    QMessageBox::warning(this, "Could not save", gui::qs(error));
    return false;
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (userPage != nullptr && !saveData()) {
        if (!gui::confirm(this, "Close without saving?",
                          "The data could not be saved. Close anyway and lose the changes?")) {
            event->ignore();
            return;
        }
    }
    event->accept();
}
