#include "MainWindow.h"

#include <QFont>
#include <QLabel>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), pages(new QStackedWidget(this)) {
    setWindowTitle("LMS - Course Registration & Prerequisite Planner");
    resize(1000, 650);

    pages->addWidget(buildWelcomePage());
    setCentralWidget(pages);

    statusBar()->showMessage("Core data structures ready");
}

QWidget* MainWindow::buildWelcomePage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setAlignment(Qt::AlignCenter);
    layout->setSpacing(12);

    QLabel* title = new QLabel("Course Registration & Prerequisite Planner");
    QFont titleFont = title->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);

    QLabel* subtitle = new QLabel("CS-214 Data Structures & Algorithms - Semester Project");
    subtitle->setAlignment(Qt::AlignCenter);

    QLabel* note = new QLabel(
        "Login and the student, faculty and admin screens will appear here.");
    note->setAlignment(Qt::AlignCenter);
    note->setStyleSheet("color: gray;");

    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(20);
    layout->addWidget(note);

    return page;
}
