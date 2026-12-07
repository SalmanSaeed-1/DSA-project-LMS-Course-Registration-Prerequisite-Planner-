#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>

class QStackedWidget;

// Main application window. Each screen (login, student, faculty, admin) will be
// one page of the stacked widget; for now only the welcome page exists.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QWidget* buildWelcomePage();

    QStackedWidget* pages;
};

#endif // MAIN_WINDOW_H
