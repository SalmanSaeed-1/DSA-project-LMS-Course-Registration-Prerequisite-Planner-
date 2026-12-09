#ifndef STUDENT_PAGE_H
#define STUDENT_PAGE_H

#include <QString>
#include <QWidget>

#include "core/Planner.h"
#include "core/Registration.h"
#include "core/Reports.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QTabWidget;
class QTableWidget;
class QTreeWidget;
class Student;
class University;
struct Course;

// Student screen:
//   Catalogue    every course (BST in-order) or one department (BST prefix
//                search), with the student's status; register from here
//   My courses   registered courses (drop) and waitlists with position (leave)
//   Transcript   grades and CGPA, can be saved to a file
//   Planner      prerequisite tree, eligibility, courses open now and the
//                semester-by-semester plan
// "Undo last action" pops the student's undo stack.
class StudentPage : public QWidget {
    Q_OBJECT

public:
    StudentPage(University& university, Student& student, const QString& exportFolder,
                QWidget* parent = nullptr);

private:
    QWidget* buildCatalogueTab();
    QWidget* buildMyCoursesTab();
    QWidget* buildTranscriptTab();
    QWidget* buildPlannerTab();

    void refresh();
    void fillCatalogue();
    void fillMyCourses();
    void showTreeAndEligibility();
    void showPlan();
    QString statusOf(const Course& course) const;

    void registerSelected();
    void checkSelected();
    void treeOfSelected();
    void dropSelected();
    void leaveSelectedWaitlist();
    void undo();
    void saveTranscript();

    University& university;
    Student& student;
    QString exportFolder;
    Registration registration;
    Planner planner;
    Reports reports;

    QLabel* summaryLabel;
    QTabWidget* tabs;
    QWidget* plannerTab;

    QLineEdit* searchField;
    QLabel* catalogueCount;
    QTableWidget* catalogueTable;

    QLabel* creditsLabel;
    QTableWidget* enrolledTable;
    QTableWidget* waitlistTable;

    QPlainTextEdit* transcriptView;

    QComboBox* courseBox;
    QTreeWidget* treeView;
    QLabel* checkLabel;
    QLabel* eligibleLabel;
    QTreeWidget* planView;
    QLabel* planLabel;
    int planMode = 0;   // 0 = no plan shown, 1 = rest of the degree, 2 = up to one course
    QString planTarget;
};

#endif // STUDENT_PAGE_H
