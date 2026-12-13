#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QString>

class LoginPage;
class QCloseEvent;
class QLabel;
class QStackedWidget;
class University;

// Main application window. It shows the login page, and after login the
// student, faculty or admin screen. Logging out (or closing the window while
// logged in) saves all data to the data folder.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(University& university, const QString& dataFolder, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void login(int role, const QString& id, const QString& password);
    void logout();
    void openUserPage(QWidget* page, const QString& name, const QString& role);
    bool saveData();
    QString summaryText() const;

    University& university;
    QString dataFolder;

    QWidget* userBox;     // name, role and logout button in the top bar
    QLabel* userLabel;
    QLabel* roleLabel;
    QStackedWidget* pages;
    LoginPage* loginPage;
    QWidget* userPage = nullptr;   // the screen of the user logged in, if any
};

#endif // MAIN_WINDOW_H
