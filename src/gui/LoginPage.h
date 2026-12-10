#ifndef LOGIN_PAGE_H
#define LOGIN_PAGE_H

#include <QWidget>

class QButtonGroup;
class QLabel;
class QLineEdit;

// Login screen: students sign in with their registration number, faculty and
// admin with their username. There are no passwords in this project.
class LoginPage : public QWidget {
    Q_OBJECT

public:
    explicit LoginPage(const QString& summary, QWidget* parent = nullptr);

    void reset();
    void showError(const QString& message);
    void setSummary(const QString& summary);

signals:
    // role: 0 = student, 1 = faculty, 2 = admin
    void loginRequested(int role, const QString& id);

private:
    void updateForRole();
    void submit();
    int role() const;

    QButtonGroup* roleGroup;
    QLabel* idLabel;
    QLineEdit* idField;
    QLabel* errorLabel;
    QLabel* sampleLabel;
    QLabel* summaryLabel;
};

#endif // LOGIN_PAGE_H
