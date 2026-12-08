#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QString>

class QStackedWidget;
class University;

// Main application window. Each screen (login, student, faculty, admin) will be
// one page of the stacked widget; for now only the welcome page exists.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(University& university, const QString& dataFolder, QWidget* parent = nullptr);

private:
    QWidget* buildWelcomePage();

    University& university;
    QString dataFolder;
    QStackedWidget* pages;
};

#endif // MAIN_WINDOW_H
