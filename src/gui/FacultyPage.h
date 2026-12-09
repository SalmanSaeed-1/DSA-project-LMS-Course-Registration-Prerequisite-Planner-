#ifndef FACULTY_PAGE_H
#define FACULTY_PAGE_H

#include <QWidget>

#include "core/Registration.h"
#include "core/Reports.h"

class QButtonGroup;
class QComboBox;
class QLabel;
class QTableWidget;
class University;
struct User;

// Faculty screen: pick one of your courses, see its class list in
// registration order (doubly linked list forward), latest first (backward)
// or by name (bubble sort), see its waitlist, and enter grades.
class FacultyPage : public QWidget {
    Q_OBJECT

public:
    FacultyPage(University& university, User& teacher, QWidget* parent = nullptr);

private:
    void fillCourse();
    void enterGrade();

    University& university;
    User& teacher;
    Registration registration;
    Reports reports;

    QComboBox* courseBox;
    QLabel* courseInfo;
    QButtonGroup* orderGroup;
    QTableWidget* classTable;
    QTableWidget* waitTable;
    QComboBox* gradeBox;
};

#endif // FACULTY_PAGE_H
