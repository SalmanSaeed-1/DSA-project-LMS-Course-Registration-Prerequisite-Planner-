#ifndef STUDENT_PAGE_H
#define STUDENT_PAGE_H

#include <QString>
#include <QWidget>

#include "GuiUtil.h"
#include "core/Planner.h"
#include "core/Registration.h"
#include "core/Reports.h"

class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;
class QTreeWidget;
class Student;
class University;
struct Course;

// Student screen:
//   Register for courses  every course (BST in-order) or one department (BST
//                         prefix search) with the student's status; click a
//                         course to see its details and register, join the
//                         waitlist, drop or leave from the panel beside it
//   My courses            registered courses (drop) and waitlists (leave)
//   Transcript            grades and CGPA, can be saved to a file
//   Degree planner        prerequisite tree, eligibility, courses open now and
//                         the semester-by-semester plan
// "Undo my last change" pops the student's undo stack.
class StudentPage : public QWidget {
    Q_OBJECT

public:
    StudentPage(University& university, Student& student, const QString& exportFolder,
                QWidget* parent = nullptr);

private:
    // Where the student stands with a course, as shown in the Status column.
    enum class State { Passed, Registered, Waitlisted, NeedsPrerequisites, OverCredits, Full, Open };
    struct Status {
        State state = State::Open;
        QString text;
        gui::Tone tone = gui::Tone::Neutral;
    };

    QWidget* buildCatalogueTab();
    QWidget* buildMyCoursesTab();
    QWidget* buildTranscriptTab();
    QWidget* buildPlannerTab();

    void refresh();
    void fillCatalogue();
    void showSelectedCourse();
    void fillMyCourses();
    void fillTranscript();
    void showTreeAndEligibility();
    void showPlan();
    Status statusOf(const Course& course) const;

    void courseAction();   // the main button of the details panel
    void registerFor(const QString& code);
    void drop(const QString& code);
    void leaveWaitlist(const QString& code);
    void showTreeOf(const QString& code);
    void undo();
    void saveTranscript();

    University& university;
    Student& student;
    QString exportFolder;
    Registration registration;
    Planner planner;
    Reports reports;

    QLabel* cgpaValue;
    QLabel* earnedValue;
    QLabel* semesterValue;
    QLabel* waitingValue;
    QPushButton* undoButton;
    QTabWidget* tabs;
    QWidget* plannerTab;

    // Register for courses
    QLineEdit* searchField;
    QLabel* catalogueCount;
    QTableWidget* catalogueTable;
    QLabel* detailTitle;
    QLabel* detailInfo;
    QLabel* detailFacts;
    QLabel* detailMessage;
    QPushButton* actionButton;
    QPushButton* treeButton;

    // My courses
    QGroupBox* enrolledGroup;
    QTableWidget* enrolledTable;
    QLabel* enrolledEmpty;
    QTableWidget* waitlistTable;
    QLabel* waitlistEmpty;

    // Transcript
    QTableWidget* transcriptTable;
    QLabel* transcriptSummary;

    // Degree planner
    QComboBox* courseBox;
    QTreeWidget* treeView;
    QLabel* checkMessage;
    QPushButton* targetButton;
    QTreeWidget* planView;
    QLabel* planMessage;
    QLabel* eligibleLabel;
    int planMode = 1;   // 1 = rest of the degree (shown at first), 2 = up to one course
    QString planTarget;
};

#endif // STUDENT_PAGE_H
