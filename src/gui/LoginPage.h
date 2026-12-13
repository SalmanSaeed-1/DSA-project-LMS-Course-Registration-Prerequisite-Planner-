#ifndef LOGIN_PAGE_H
#define LOGIN_PAGE_H

#include <QWidget>

class QButtonGroup;
class QCheckBox;
class QLabel;
class QLineEdit;

// Login screen: students sign in with their registration number and
// password, faculty and admin with their username and password.
class LoginPage : public QWidget {
    Q_OBJECT

public:
    explicit LoginPage(const QString& summary, QWidget* parent = nullptr);

    void reset();
    void showError(const QString& message);
    void setSummary(const QString& summary);

signals:
    // role: 0 = student, 1 = faculty, 2 = admin
    void loginRequested(int role, const QString& id, const QString& password);

private:
    void updateForRole();
    void submit();
    int role() const;

    QButtonGroup* roleGroup;
    QLabel* idLabel;
    QLineEdit* idField;
    QLineEdit* passwordField;
    QCheckBox* showPassword;
    QLabel* errorLabel;
    QLabel* sampleLabel;
    QLabel* summaryLabel;
};

#endif // LOGIN_PAGE_H
