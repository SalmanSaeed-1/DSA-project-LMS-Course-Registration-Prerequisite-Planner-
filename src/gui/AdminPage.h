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
class QSpinBox;
class QTableWidget;
class QTreeWidget;
class University;

// Admin screen:
//   Courses       add courses and prerequisites (loops are refused), change
//                 capacity (fills seats from the waitlist) and teacher
//   Students      add and delete students
//   Faculty       add and delete faculty
//   Reports       merit list (merge sort), most demanded courses (insertion
//                 sort), full sections
//   Prerequisites cycle check (DFS), curriculum order (DFS topological sort),
//                 impact of failing (BFS), prerequisite tree (DFS)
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
    void showCurriculum();
    void showImpact();
    void showTree();

    void addCourse();
    void changeCapacity();
    void changeTeacher();
    void addPrerequisite();
    void addStudent();
    void deleteStudent();
    void addFaculty();
    void deleteFaculty();
    void checkCycles();

    University& university;
    Registration registration;
    Planner planner;
    Reports reports;

    // Courses tab
    QTableWidget* courseTable;
    QLineEdit* newCode;
    QLineEdit* newTitle;
    QSpinBox* newCredits;
    QSpinBox* newCapacity;
    QComboBox* newTeacher;
    QLabel* selectedLabel;
    QSpinBox* capacityBox;
    QComboBox* teacherBox;
    QComboBox* prerequisiteBox;

    // Students and faculty tabs
    QTableWidget* studentTable;
    QLineEdit* newRegNo;
    QLineEdit* newStudentName;
    QTableWidget* facultyTable;
    QLineEdit* newUsername;
    QLineEdit* newFacultyName;

    // Reports tab
    QTableWidget* meritTable;
    QTableWidget* demandTable;
    QTableWidget* fullTable;

    // Prerequisites tab
    QLabel* cycleLabel;
    QTableWidget* curriculumTable;
    QComboBox* impactBox;
    QLabel* impactLabel;
    QTableWidget* impactTable;
    QComboBox* treeBox;
    QTreeWidget* treeView;
};

#endif // ADMIN_PAGE_H
