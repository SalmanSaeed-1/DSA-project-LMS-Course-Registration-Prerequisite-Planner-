#ifndef ADMIN_PAGE_H
#define ADMIN_PAGE_H

#include <QString>
#include <QWidget>

#include "core/Planner.h"
#include "core/Registration.h"
#include "core/Reports.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTreeWidget;
class University;

// Admin screen:
//   Courses       catalogue with department search (BST prefix search), add
//                 courses and prerequisites (loops are refused), change
//                 capacity (fills seats from the waitlist) and teacher
//   Students      add and delete students, give them a new password
//   Faculty       add and delete faculty, give them a new password
//   Reports       merit list (merge sort), most demanded courses (insertion
//                 sort), full sections
//   Prerequisite graph  cycle check (DFS), curriculum order (DFS topological
//                 sort), impact of failing (BFS), prerequisite tree (DFS)
class AdminPage : public QWidget {
    Q_OBJECT

public:
    explicit AdminPage(University& university, QWidget* parent = nullptr);

private:
    QWidget* buildCoursesTab();
    QWidget* buildStudentsTab();
    QWidget* buildFacultyTab();
    QWidget* buildReportsTab();
    QWidget* buildGraphTab();

    void refresh();
    void fillCourses();
    void fillStudents();
    void fillFaculty();
    void fillReports();
    void fillCombos();
    void selectedCourseChanged();
    void selectedStudentChanged();
    void selectedFacultyChanged();
    void showCurriculum();
    void showImpact();
    void showTree();

    void addCourse();
    void changeCapacity();
    void changeTeacher();
    void addPrerequisite();
    void addStudent();
    void deleteStudent();
    void newStudentPassword();
    void addFaculty();
    void deleteFaculty();
    void newFacultyPassword();
    void checkCycles();

    University& university;
    Registration registration;
    Planner planner;
    Reports reports;

    // Courses tab
    QLineEdit* courseSearch;
    QLabel* courseCount;
    QTableWidget* courseTable;
    QLabel* selectedTitle;
    QLabel* selectedInfo;
    QWidget* editBox;   // the controls below, shown when a course is selected
    QSpinBox* capacityBox;
    QComboBox* teacherBox;
    QComboBox* prerequisiteBox;

    // Students and faculty tabs
    QTableWidget* studentTable;
    QPushButton* studentPasswordButton;
    QPushButton* deleteStudentButton;
    QTableWidget* facultyTable;
    QPushButton* facultyPasswordButton;
    QPushButton* deleteFacultyButton;

    // Reports tab
    QTableWidget* meritTable;
    QTableWidget* demandTable;
    QTableWidget* fullTable;
    QLabel* fullEmpty;

    // Prerequisite graph tab
    QLabel* cycleLabel;
    QTableWidget* curriculumTable;
    QComboBox* impactBox;
    QLabel* impactLabel;
    QTableWidget* impactTable;
    QComboBox* treeBox;
    QTreeWidget* treeView;
};

#endif // ADMIN_PAGE_H
