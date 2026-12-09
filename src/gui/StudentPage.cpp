#include "StudentPage.h"

#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QFont>
#include <QFontDatabase>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "GuiUtil.h"
#include "core/Course.h"
#include "core/Student.h"
#include "core/TextUtil.h"
#include "core/University.h"
#include "core/User.h"

using namespace gui;

namespace {

QString teacherName(const University& university, const Course& course) {
    const User* teacher = university.findUser(course.teacher);
    return teacher != nullptr ? qs(teacher->name) : qs(course.teacher);
}

QString joinList(const SinglyLinkedList<std::string>& list) {
    QString text;
    for (auto* node = list.getHead(); node != nullptr; node = node->next) {
        if (!text.isEmpty()) text += ", ";
        text += qs(node->data);
    }
    return text;
}

}  // namespace

StudentPage::StudentPage(University& university, Student& student, const QString& exportFolder,
                         QWidget* parent)
    : QWidget(parent),
      university(university),
      student(student),
      exportFolder(exportFolder),
      registration(university),
      planner(university),
      reports(university) {
    summaryLabel = new QLabel;
    QPushButton* undoButton = new QPushButton("Undo last action");
    undoButton->setToolTip("Undo your last register, drop or waitlist action");
    QHBoxLayout* header = new QHBoxLayout;
    header->addWidget(summaryLabel);
    header->addStretch();
    header->addWidget(undoButton);

    tabs = new QTabWidget;
    tabs->addTab(buildCatalogueTab(), "Course catalogue");
    tabs->addTab(buildMyCoursesTab(), "My courses");
    tabs->addTab(buildTranscriptTab(), "Transcript");
    plannerTab = buildPlannerTab();
    tabs->addTab(plannerTab, "Planner");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(header);
    layout->addWidget(tabs);

    connect(undoButton, &QPushButton::clicked, this, [this] { undo(); });
    refresh();
}

// ---------------------------------------------------------------------------
// Tabs
// ---------------------------------------------------------------------------

QWidget* StudentPage::buildCatalogueTab() {
    searchField = new QLineEdit;
    searchField->setPlaceholderText("Department or start of a code, e.g. CS, AI or MT2");
    searchField->setClearButtonEnabled(true);
    catalogueCount = new QLabel;

    catalogueTable = makeTable(
        {"Code", "Title", "Credits", "Seats", "Waitlist", "Teacher", "Prerequisites", "For you"});

    QPushButton* registerButton = new QPushButton("Register for selected course");
    QPushButton* checkButton = new QPushButton("Check eligibility");
    QPushButton* treeButton = new QPushButton("Show prerequisite tree");

    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Search:"));
    searchRow->addWidget(searchField, 1);
    searchRow->addWidget(catalogueCount);

    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(registerButton);
    buttons->addWidget(checkButton);
    buttons->addWidget(treeButton);
    buttons->addStretch();

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addLayout(searchRow);
    layout->addWidget(catalogueTable);
    layout->addLayout(buttons);

    connect(searchField, &QLineEdit::textChanged, this, [this] { fillCatalogue(); });
    connect(registerButton, &QPushButton::clicked, this, [this] { registerSelected(); });
    connect(checkButton, &QPushButton::clicked, this, [this] { checkSelected(); });
    connect(treeButton, &QPushButton::clicked, this, [this] { treeOfSelected(); });
    connect(catalogueTable, &QTableWidget::cellDoubleClicked, this, [this] { checkSelected(); });
    return tab;
}

QWidget* StudentPage::buildMyCoursesTab() {
    creditsLabel = new QLabel;
    enrolledTable = makeTable({"Code", "Title", "Credits", "Teacher", "Seats"});
    waitlistTable = makeTable({"Code", "Title", "Your position", "Waiting", "Seats"});

    QPushButton* dropButton = new QPushButton("Drop selected course");
    QPushButton* leaveButton = new QPushButton("Leave selected waitlist");

    QVBoxLayout* enrolledLayout = new QVBoxLayout;
    enrolledLayout->addWidget(creditsLabel);
    enrolledLayout->addWidget(enrolledTable);
    QHBoxLayout* dropRow = new QHBoxLayout;
    dropRow->addWidget(dropButton);
    dropRow->addStretch();
    enrolledLayout->addLayout(dropRow);

    QVBoxLayout* waitLayout = new QVBoxLayout;
    waitLayout->addWidget(waitlistTable);
    QHBoxLayout* leaveRow = new QHBoxLayout;
    leaveRow->addWidget(leaveButton);
    leaveRow->addStretch();
    waitLayout->addLayout(leaveRow);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(makeGroup("Registered this semester", enrolledLayout), 3);
    layout->addWidget(makeGroup("Waitlists", waitLayout), 2);

    connect(dropButton, &QPushButton::clicked, this, [this] { dropSelected(); });
    connect(leaveButton, &QPushButton::clicked, this, [this] { leaveSelectedWaitlist(); });
    return tab;
}

QWidget* StudentPage::buildTranscriptTab() {
    transcriptView = new QPlainTextEdit;
    transcriptView->setReadOnly(true);
    transcriptView->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    QPushButton* saveButton = new QPushButton("Save transcript to a file");
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addWidget(saveButton);
    buttons->addStretch();

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(transcriptView);
    layout->addLayout(buttons);

    connect(saveButton, &QPushButton::clicked, this, [this] { saveTranscript(); });
    return tab;
}

QWidget* StudentPage::buildPlannerTab() {
    courseBox = new QComboBox;
    fillCourseCombo(courseBox, university);

    treeView = makeTree({"Course", "Title", "Status"});
    checkLabel = makeNote();

    QVBoxLayout* treeLayout = new QVBoxLayout;
    QHBoxLayout* courseRow = new QHBoxLayout;
    courseRow->addWidget(new QLabel("Course:"));
    courseRow->addWidget(courseBox, 1);
    treeLayout->addLayout(courseRow);
    treeLayout->addWidget(treeView);
    treeLayout->addWidget(checkLabel);

    QPushButton* degreeButton = new QPushButton("Plan the rest of my degree");
    QPushButton* targetButton = new QPushButton("Plan up to the selected course");
    planView = makeTree({"Semester / course", "Title", "Credits"});
    planLabel = makeNote("Each semester has at most 18 credits, and every course comes after "
                         "its prerequisites.");
    eligibleLabel = makeNote();

    QVBoxLayout* planLayout = new QVBoxLayout;
    QHBoxLayout* planButtons = new QHBoxLayout;
    planButtons->addWidget(degreeButton);
    planButtons->addWidget(targetButton);
    planButtons->addStretch();
    planLayout->addLayout(planButtons);
    planLayout->addWidget(planView);
    planLayout->addWidget(planLabel);
    planLayout->addWidget(eligibleLabel);

    QSplitter* splitter = new QSplitter;
    splitter->addWidget(makeGroup("Prerequisite tree and eligibility", treeLayout));
    splitter->addWidget(makeGroup("Semester plan", planLayout));

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(splitter);

    connect(courseBox, &QComboBox::currentIndexChanged, this, [this] { showTreeAndEligibility(); });
    connect(degreeButton, &QPushButton::clicked, this, [this] {
        planMode = 1;
        showPlan();
    });
    connect(targetButton, &QPushButton::clicked, this, [this] {
        planMode = 2;
        planTarget = comboCode(courseBox);
        showPlan();
    });
    return tab;
}

// ---------------------------------------------------------------------------
// Filling the views
// ---------------------------------------------------------------------------

void StudentPage::refresh() {
    summaryLabel->setText(QString("CGPA %1     Credits earned %2     This semester %3 of %4 credits")
                              .arg(number(student.cgpa()))
                              .arg(student.creditsEarned())
                              .arg(university.currentCredits(student))
                              .arg(University::MAX_CREDITS_PER_SEMESTER));
    fillCatalogue();
    fillMyCourses();
    transcriptView->setPlainText(qs(reports.transcriptText(student)));
    showTreeAndEligibility();

    SinglyLinkedList<std::string> open;
    planner.eligibleCourses(student, open);
    eligibleLabel->setText("Courses whose prerequisites you have all passed: " +
                           (open.isEmpty() ? QString("none right now.") : joinList(open) + "."));
    if (planMode != 0) {
        showPlan();
    }
}

QString StudentPage::statusOf(const Course& course) const {
    if (student.hasPassed(course.code)) return "Passed";
    if (student.isEnrolled(course.code)) return "Registered";
    if (student.isWaitlisted(course.code)) {
        return QString("Waitlist, position %1").arg(registration.waitlistPosition(student, course));
    }
    Eligibility eligibility;
    registration.checkEligibility(student, course, eligibility);
    if (!eligibility.missingPrerequisites.isEmpty()) {
        return "Needs " + joinList(eligibility.missingPrerequisites);
    }
    if (eligibility.overCreditLimit) return "Over 18 credits";
    if (course.isFull()) return "Full: you can join the waitlist";
    return "Open";
}

void StudentPage::fillCatalogue() {
    clearRows(catalogueTable);
    SinglyLinkedList<Course*> courses;
    std::string prefix = toUpper(ss(searchField->text()));
    if (prefix.empty()) {
        university.catalogue().inOrder(courses);                // BST in-order: by code
    } else {
        university.catalogue().prefixSearch(prefix, courses);   // BST prefix search
    }

    for (auto* node = courses.getHead(); node != nullptr; node = node->next) {
        const Course& course = *node->data;
        QString status = statusOf(course);
        addRow(catalogueTable,
               {qs(course.code), qs(course.title), QString::number(course.credits),
                seatsText(course), QString::number(course.waitlist.size()),
                teacherName(university, course), prerequisitesText(university, course), status});
        QColor colour = status == "Open" || status == "Passed" ? QColor(46, 125, 50)
                        : status.startsWith("Needs") || status.startsWith("Over")
                            ? QColor(198, 40, 40)
                            : QColor(21, 101, 192);
        catalogueTable->item(catalogueTable->rowCount() - 1, 7)->setForeground(QBrush(colour));
    }
    fitColumns(catalogueTable);
    catalogueCount->setText(QString("%1 courses").arg(courses.size()));
}

void StudentPage::fillMyCourses() {
    creditsLabel->setText(QString("%1 of %2 credits")
                              .arg(university.currentCredits(student))
                              .arg(University::MAX_CREDITS_PER_SEMESTER));

    clearRows(enrolledTable);
    for (auto* node = student.enrolled.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data);
        if (course == nullptr) continue;
        addRow(enrolledTable, {qs(course->code), qs(course->title),
                               QString::number(course->credits),
                               teacherName(university, *course), seatsText(*course)});
    }
    fitColumns(enrolledTable);

    clearRows(waitlistTable);
    for (auto* node = student.waitlisted.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data);
        if (course == nullptr) continue;
        addRow(waitlistTable,
               {qs(course->code), qs(course->title),
                QString::number(registration.waitlistPosition(student, *course)),
                QString::number(course->waitlist.size()), seatsText(*course)});
    }
    fitColumns(waitlistTable);
}

void StudentPage::showTreeAndEligibility() {
    QString code = comboCode(courseBox);
    if (code.isEmpty()) {
        return;
    }
    SinglyLinkedList<TreeLine> lines;
    std::string error;
    if (!planner.prerequisiteTree(ss(code), &student, lines, error)) {
        checkLabel->setText(qs(error));
        return;
    }
    fillPrerequisiteTree(treeView, lines, university);

    CourseCheck check;
    if (planner.checkCourse(student, ss(code), check, error)) {
        checkLabel->setText(qs(check.message));
    }
}

void StudentPage::showPlan() {
    SemesterPlan plan;
    std::string error;
    std::string target = planMode == 2 ? ss(planTarget) : std::string();
    planView->clear();
    if (!planner.planSemesters(student, plan, error, target)) {
        planLabel->setText(qs(error));
        return;
    }

    // One top-level item per semester, its courses underneath.
    auto* node = plan.courses.getHead();
    for (int semester = 1; semester <= plan.semesterCount; semester++) {
        QTreeWidgetItem* semesterItem = new QTreeWidgetItem(planView);
        semesterItem->setText(0, QString("Semester %1").arg(semester));
        semesterItem->setText(2, QString::number(plan.creditsInSemester(semester)));
        QFont bold = semesterItem->font(0);
        bold.setBold(true);
        semesterItem->setFont(0, bold);
        for (; node != nullptr && node->data.semester == semester; node = node->next) {
            const Course* course = university.findCourse(node->data.code);
            QTreeWidgetItem* item = new QTreeWidgetItem(semesterItem);
            item->setText(0, qs(node->data.code));
            item->setText(1, course != nullptr ? qs(course->title) : QString());
            item->setText(2, QString::number(node->data.credits));
        }
    }
    planView->expandAll();
    planView->resizeColumnToContents(0);
    planView->resizeColumnToContents(1);
    planLabel->setText(qs(plan.message));
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------

void StudentPage::registerSelected() {
    QString code = selectedText(catalogueTable);
    if (code.isEmpty()) {
        showError(this, "Select a course in the catalogue first.");
        return;
    }
    showResult(this, registration.registerCourse(student.regNo, ss(code)));
    refresh();
}

void StudentPage::checkSelected() {
    QString code = selectedText(catalogueTable);
    if (code.isEmpty()) {
        showError(this, "Select a course in the catalogue first.");
        return;
    }
    CourseCheck check;
    std::string error;
    if (!planner.checkCourse(student, ss(code), check, error)) {
        showError(this, qs(error));
        return;
    }
    QMessageBox::information(this, "Eligibility for " + code, qs(check.message));
}

void StudentPage::treeOfSelected() {
    QString code = selectedText(catalogueTable);
    if (code.isEmpty()) {
        showError(this, "Select a course in the catalogue first.");
        return;
    }
    int index = courseBox->findData(code);
    if (index >= 0) courseBox->setCurrentIndex(index);
    showTreeAndEligibility();
    tabs->setCurrentWidget(plannerTab);
}

void StudentPage::dropSelected() {
    QString code = selectedText(enrolledTable);
    if (code.isEmpty()) {
        showError(this, "Select one of your registered courses first.");
        return;
    }
    showResult(this, registration.dropCourse(student.regNo, ss(code)));
    refresh();
}

void StudentPage::leaveSelectedWaitlist() {
    QString code = selectedText(waitlistTable);
    if (code.isEmpty()) {
        showError(this, "Select one of your waitlists first.");
        return;
    }
    showResult(this, registration.leaveWaitlist(student.regNo, ss(code)));
    refresh();
}

void StudentPage::undo() {
    showResult(this, registration.undoLastAction(student.regNo));
    refresh();
}

void StudentPage::saveTranscript() {
    std::string path;
    std::string error;
    if (!reports.exportTranscript(student, ss(exportFolder), path, error)) {
        showError(this, qs(error));
        return;
    }
    QMessageBox::information(this, "Transcript saved",
                             "Saved to\n" + QDir::toNativeSeparators(qs(path)));
}
