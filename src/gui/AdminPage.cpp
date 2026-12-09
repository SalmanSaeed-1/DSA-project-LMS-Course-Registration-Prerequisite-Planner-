#include "AdminPage.h"

#include <QComboBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "GuiUtil.h"
#include "core/Course.h"
#include "core/Student.h"
#include "core/University.h"
#include "core/User.h"
#include "ds/BST.h"

using namespace gui;

namespace {

QHBoxLayout* buttonRow(std::initializer_list<QPushButton*> buttons) {
    QHBoxLayout* row = new QHBoxLayout;
    for (QPushButton* button : buttons) row->addWidget(button);
    row->addStretch();
    return row;
}

// Faculty members sorted by username (BST in-order).
void sortedFaculty(const University& university, SinglyLinkedList<User*>& out) {
    BST<std::string, User*> byUsername;
    university.users().forEach([&](const std::string& username, User* user) {
        if (user->role == Role::Faculty) byUsername.insert(username, user);
    });
    byUsername.inOrder(out);
}

void fillFacultyCombo(QComboBox* combo, const University& university) {
    QString keep = comboCode(combo);
    combo->clear();
    SinglyLinkedList<User*> faculty;
    sortedFaculty(university, faculty);
    for (auto* node = faculty.getHead(); node != nullptr; node = node->next) {
        combo->addItem(qs(node->data->name + " (" + node->data->username + ")"),
                       qs(node->data->username));
    }
    int index = combo->findData(keep);
    if (index >= 0) combo->setCurrentIndex(index);
}

}  // namespace

AdminPage::AdminPage(University& university, QWidget* parent)
    : QWidget(parent),
      university(university),
      registration(university),
      planner(university),
      reports(university) {
    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(buildCoursesTab(), "Courses");
    tabs->addTab(buildStudentsTab(), "Students");
    tabs->addTab(buildFacultyTab(), "Faculty");
    tabs->addTab(buildReportsTab(), "Reports");
    tabs->addTab(buildGraphTab(), "Prerequisite graph");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(tabs);
    refresh();
}

// ---------------------------------------------------------------------------
// Tabs
// ---------------------------------------------------------------------------

QWidget* AdminPage::buildCoursesTab() {
    courseTable = makeTable(
        {"Code", "Title", "Credits", "Seats", "Waitlist", "Teacher", "Prerequisites"});

    newCode = new QLineEdit;
    newCode->setPlaceholderText("e.g. CS341");
    newTitle = new QLineEdit;
    newCredits = new QSpinBox;
    newCredits->setRange(1, 6);
    newCredits->setValue(3);
    newCapacity = new QSpinBox;
    newCapacity->setRange(1, 500);
    newCapacity->setValue(40);
    newTeacher = new QComboBox;
    QPushButton* addButton = new QPushButton("Add course");

    QFormLayout* addForm = new QFormLayout;
    addForm->addRow("Code", newCode);
    addForm->addRow("Title", newTitle);
    addForm->addRow("Credits", newCredits);
    addForm->addRow("Seats", newCapacity);
    addForm->addRow("Teacher", newTeacher);
    addForm->addRow(QString(), addButton);

    selectedLabel = new QLabel;
    capacityBox = new QSpinBox;
    capacityBox->setRange(1, 500);
    teacherBox = new QComboBox;
    prerequisiteBox = new QComboBox;
    QPushButton* capacityButton = new QPushButton("Set seats");
    QPushButton* teacherButton = new QPushButton("Change teacher");
    QPushButton* prerequisiteButton = new QPushButton("Add prerequisite");

    QGridLayout* editGrid = new QGridLayout;
    editGrid->addWidget(selectedLabel, 0, 0, 1, 3);
    editGrid->addWidget(new QLabel("Seats"), 1, 0);
    editGrid->addWidget(capacityBox, 1, 1);
    editGrid->addWidget(capacityButton, 1, 2);
    editGrid->addWidget(new QLabel("Teacher"), 2, 0);
    editGrid->addWidget(teacherBox, 2, 1);
    editGrid->addWidget(teacherButton, 2, 2);
    editGrid->addWidget(new QLabel("Needs"), 3, 0);
    editGrid->addWidget(prerequisiteBox, 3, 1);
    editGrid->addWidget(prerequisiteButton, 3, 2);
    editGrid->addWidget(makeNote("More seats move students in from the waitlist. A "
                                 "prerequisite that would create a loop is refused."),
                        4, 0, 1, 3);
    editGrid->setColumnStretch(1, 1);
    editGrid->setRowStretch(5, 1);

    QHBoxLayout* forms = new QHBoxLayout;
    forms->addWidget(makeGroup("Add a course", addForm));
    forms->addWidget(makeGroup("Selected course", editGrid), 1);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(courseTable, 1);
    layout->addLayout(forms);

    connect(courseTable, &QTableWidget::itemSelectionChanged, this,
            [this] { selectedCourseChanged(); });
    connect(addButton, &QPushButton::clicked, this, [this] { addCourse(); });
    connect(capacityButton, &QPushButton::clicked, this, [this] { changeCapacity(); });
    connect(teacherButton, &QPushButton::clicked, this, [this] { changeTeacher(); });
    connect(prerequisiteButton, &QPushButton::clicked, this, [this] { addPrerequisite(); });
    return tab;
}

QWidget* AdminPage::buildStudentsTab() {
    studentTable = makeTable({"Reg. No", "Name", "CGPA", "Credits earned", "Credits now",
                              "Registered", "Waitlisted"});
    newRegNo = new QLineEdit;
    newRegNo->setPlaceholderText("Registration number");
    newStudentName = new QLineEdit;
    newStudentName->setPlaceholderText("Full name");
    QPushButton* addButton = new QPushButton("Add student");
    QPushButton* deleteButton = new QPushButton("Delete selected student");

    QHBoxLayout* addRowLayout = new QHBoxLayout;
    addRowLayout->addWidget(newRegNo);
    addRowLayout->addWidget(newStudentName, 1);
    addRowLayout->addWidget(addButton);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(studentTable, 1);
    layout->addLayout(buttonRow({deleteButton}));
    layout->addWidget(makeGroup("Add a student", addRowLayout));

    connect(addButton, &QPushButton::clicked, this, [this] { addStudent(); });
    connect(newStudentName, &QLineEdit::returnPressed, this, [this] { addStudent(); });
    connect(deleteButton, &QPushButton::clicked, this, [this] { deleteStudent(); });
    return tab;
}

QWidget* AdminPage::buildFacultyTab() {
    facultyTable = makeTable({"Username", "Name", "Courses"});
    newUsername = new QLineEdit;
    newUsername->setPlaceholderText("Username, e.g. dr.khan");
    newFacultyName = new QLineEdit;
    newFacultyName->setPlaceholderText("Full name");
    QPushButton* addButton = new QPushButton("Add faculty");
    QPushButton* deleteButton = new QPushButton("Delete selected faculty");

    QHBoxLayout* addRowLayout = new QHBoxLayout;
    addRowLayout->addWidget(newUsername);
    addRowLayout->addWidget(newFacultyName, 1);
    addRowLayout->addWidget(addButton);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(facultyTable, 1);
    layout->addLayout(buttonRow({deleteButton}));
    layout->addWidget(makeNote("A teacher can only be deleted once their courses have another "
                               "teacher (Courses tab, Change teacher)."));
    layout->addWidget(makeGroup("Add a faculty member", addRowLayout));

    connect(addButton, &QPushButton::clicked, this, [this] { addFaculty(); });
    connect(newFacultyName, &QLineEdit::returnPressed, this, [this] { addFaculty(); });
    connect(deleteButton, &QPushButton::clicked, this, [this] { deleteFaculty(); });
    return tab;
}

QWidget* AdminPage::buildReportsTab() {
    meritTable = makeTable({"Rank", "Reg. No", "Name", "CGPA", "Credits earned"});
    demandTable = makeTable({"#", "Code", "Title", "Registered", "Waitlisted", "Demand", "Seats"});
    fullTable = makeTable({"Code", "Title", "Seats", "Waitlisted", "Teacher"});

    auto page = [](const QString& note, QTableWidget* table) {
        QWidget* widget = new QWidget;
        QVBoxLayout* layout = new QVBoxLayout(widget);
        layout->addWidget(makeNote(note));
        layout->addWidget(table, 1);
        return widget;
    };

    QTabWidget* inner = new QTabWidget;
    inner->addTab(page("Students by CGPA, highest first (merge sort). Students with the same "
                       "CGPA share a rank; students without grades are not ranked.",
                       meritTable),
                  "Merit list");
    inner->addTab(page("Courses by demand = registered + waitlisted students, highest first "
                       "(insertion sort).",
                       demandTable),
                  "Most demanded courses");
    inner->addTab(page("Courses with no free seat.", fullTable), "Full sections");

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(inner);
    return tab;
}

QWidget* AdminPage::buildGraphTab() {
    QPushButton* cycleButton = new QPushButton("Check for cycles");
    cycleLabel = makeNote();
    QVBoxLayout* cycleLayout = new QVBoxLayout;
    cycleLayout->addLayout(buttonRow({cycleButton}));
    cycleLayout->addWidget(cycleLabel);
    cycleLayout->addStretch();

    curriculumTable = makeTable({"#", "Code", "Title", "Prerequisites"});
    QVBoxLayout* curriculumLayout = new QVBoxLayout;
    curriculumLayout->addWidget(makeNote("Every course after all of its prerequisites "
                                         "(DFS topological sort)."));
    curriculumLayout->addWidget(curriculumTable);

    impactBox = new QComboBox;
    impactLabel = makeNote();
    impactTable = makeTable({"Course", "Title", "Steps away"});
    QVBoxLayout* impactLayout = new QVBoxLayout;
    QHBoxLayout* impactRow = new QHBoxLayout;
    impactRow->addWidget(new QLabel("If a student fails"));
    impactRow->addWidget(impactBox, 1);
    impactLayout->addLayout(impactRow);
    impactLayout->addWidget(impactLabel);
    impactLayout->addWidget(impactTable);

    treeBox = new QComboBox;
    treeView = makeTree({"Course", "Title"});
    QVBoxLayout* treeLayout = new QVBoxLayout;
    treeLayout->addWidget(treeBox);
    treeLayout->addWidget(treeView);

    QWidget* tab = new QWidget;
    QGridLayout* grid = new QGridLayout(tab);
    grid->addWidget(makeGroup("Cycle detection", cycleLayout), 0, 0);
    grid->addWidget(makeGroup("Impact of failing a course (BFS)", impactLayout), 0, 1, 2, 1);
    grid->addWidget(makeGroup("Curriculum order", curriculumLayout), 1, 0, 2, 1);
    grid->addWidget(makeGroup("Prerequisite tree (DFS)", treeLayout), 2, 1);
    grid->setRowStretch(1, 1);
    grid->setRowStretch(2, 1);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 1);

    connect(cycleButton, &QPushButton::clicked, this, [this] { checkCycles(); });
    connect(impactBox, &QComboBox::currentIndexChanged, this, [this] { showImpact(); });
    connect(treeBox, &QComboBox::currentIndexChanged, this, [this] { showTree(); });
    return tab;
}

// ---------------------------------------------------------------------------
// Filling the views
// ---------------------------------------------------------------------------

void AdminPage::refresh() {
    fillCombos();
    fillCourses();
    fillStudents();
    fillFaculty();
    fillReports();
    showCurriculum();
    showImpact();
    showTree();
}

void AdminPage::fillCombos() {
    QSignalBlocker blockImpact(impactBox);
    QSignalBlocker blockTree(treeBox);
    fillCourseCombo(impactBox, university);
    fillCourseCombo(treeBox, university);
    fillCourseCombo(prerequisiteBox, university);
    fillFacultyCombo(newTeacher, university);
    fillFacultyCombo(teacherBox, university);
}

void AdminPage::fillCourses() {
    QString keep = selectedText(courseTable);
    {
        QSignalBlocker block(courseTable);
        clearRows(courseTable);
        SinglyLinkedList<Course*> courses;
        university.catalogue().inOrder(courses);
        for (auto* node = courses.getHead(); node != nullptr; node = node->next) {
            const Course& course = *node->data;
            const User* teacher = university.findUser(course.teacher);
            addRow(courseTable, {qs(course.code), qs(course.title), QString::number(course.credits),
                                 seatsText(course), QString::number(course.waitlist.size()),
                                 teacher != nullptr ? qs(teacher->name) : qs(course.teacher),
                                 prerequisitesText(university, course)});
        }
        fitColumns(courseTable);
        for (int row = 0; row < courseTable->rowCount(); row++) {
            if (courseTable->item(row, 0)->text() == keep) courseTable->selectRow(row);
        }
    }
    selectedCourseChanged();
}

void AdminPage::selectedCourseChanged() {
    const Course* course = university.findCourse(ss(selectedText(courseTable)));
    if (course == nullptr) {
        selectedLabel->setText("Select a course in the table above.");
        return;
    }
    selectedLabel->setText(qs("<b>" + course->code + "</b> " + course->title));
    capacityBox->setValue(course->capacity);
    int index = teacherBox->findData(qs(course->teacher));
    if (index >= 0) teacherBox->setCurrentIndex(index);
}

void AdminPage::fillStudents() {
    clearRows(studentTable);
    BST<std::string, Student*> byRegNo;   // sorted by registration number
    university.students().forEach(
        [&](const std::string& regNo, Student* student) { byRegNo.insert(regNo, student); });
    SinglyLinkedList<Student*> students;
    byRegNo.inOrder(students);

    for (auto* node = students.getHead(); node != nullptr; node = node->next) {
        const Student& s = *node->data;
        addRow(studentTable, {qs(s.regNo), qs(s.name),
                              s.transcript.isEmpty() ? QString("-") : number(s.cgpa()),
                              QString::number(s.creditsEarned()),
                              QString::number(university.currentCredits(s)),
                              QString::number(s.enrolled.size()),
                              QString::number(s.waitlisted.size())});
    }
    fitColumns(studentTable);
}

void AdminPage::fillFaculty() {
    clearRows(facultyTable);
    SinglyLinkedList<User*> faculty;
    sortedFaculty(university, faculty);
    for (auto* node = faculty.getHead(); node != nullptr; node = node->next) {
        QString courses;
        for (auto* c = node->data->courses.getHead(); c != nullptr; c = c->next) {
            if (!courses.isEmpty()) courses += ", ";
            courses += qs(c->data);
        }
        addRow(facultyTable, {qs(node->data->username), qs(node->data->name),
                              courses.isEmpty() ? QString("-") : courses});
    }
    fitColumns(facultyTable);
}

void AdminPage::fillReports() {
    clearRows(meritTable);
    SinglyLinkedList<MeritEntry> merit;
    reports.meritList(merit);
    for (auto* node = merit.getHead(); node != nullptr; node = node->next) {
        const MeritEntry& entry = node->data;
        addRow(meritTable, {QString::number(entry.rank), qs(entry.student->regNo),
                            qs(entry.student->name), number(entry.cgpa),
                            QString::number(entry.creditsEarned)});
    }
    fitColumns(meritTable);

    clearRows(demandTable);
    SinglyLinkedList<CourseDemand> demand;
    reports.mostDemanded(demand);
    int position = 1;
    for (auto* node = demand.getHead(); node != nullptr; node = node->next, position++) {
        const CourseDemand& item = node->data;
        addRow(demandTable, {QString::number(position), qs(item.course->code),
                             qs(item.course->title), QString::number(item.registered),
                             QString::number(item.waiting), QString::number(item.demand()),
                             seatsText(*item.course)});
    }
    fitColumns(demandTable);

    clearRows(fullTable);
    reports.fullSections(demand);
    for (auto* node = demand.getHead(); node != nullptr; node = node->next) {
        const Course& course = *node->data.course;
        const User* teacher = university.findUser(course.teacher);
        addRow(fullTable, {qs(course.code), qs(course.title), seatsText(course),
                           QString::number(node->data.waiting),
                           teacher != nullptr ? qs(teacher->name) : qs(course.teacher)});
    }
    fitColumns(fullTable);
}

void AdminPage::showCurriculum() {
    clearRows(curriculumTable);
    SinglyLinkedList<std::string> order;
    if (!planner.curriculumOrder(order)) {
        addRow(curriculumTable, {"-", "-", "The prerequisites contain a loop, so no order exists."});
        return;
    }
    int position = 1;
    for (auto* node = order.getHead(); node != nullptr; node = node->next, position++) {
        const Course* course = university.findCourse(node->data);
        addRow(curriculumTable, {QString::number(position), qs(node->data),
                                 course != nullptr ? qs(course->title) : QString(),
                                 course != nullptr ? prerequisitesText(university, *course)
                                                   : QString()});
    }
    fitColumns(curriculumTable);
}

void AdminPage::showImpact() {
    clearRows(impactTable);
    ImpactReport report;
    std::string error;
    if (!planner.impactOfFailing(ss(comboCode(impactBox)), report, error)) {
        impactLabel->setText(qs(error));
        return;
    }
    impactLabel->setText(qs(report.message));
    for (auto* node = report.delayed.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data.code);
        addRow(impactTable, {qs(node->data.code),
                             course != nullptr ? qs(course->title) : QString(),
                             QString::number(node->data.steps)});
    }
    fitColumns(impactTable);
}

void AdminPage::showTree() {
    SinglyLinkedList<TreeLine> lines;
    std::string error;
    if (planner.prerequisiteTree(ss(comboCode(treeBox)), nullptr, lines, error)) {
        fillPrerequisiteTree(treeView, lines, university);
    } else {
        treeView->clear();
    }
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------

void AdminPage::addCourse() {
    std::string error;
    Course* course = university.addCourse(ss(newCode->text()), ss(newTitle->text()),
                                          newCredits->value(), newCapacity->value(),
                                          ss(comboCode(newTeacher)), error);
    if (course == nullptr) {
        showError(this, qs(error));
        return;
    }
    newCode->clear();
    newTitle->clear();
    refresh();
    QMessageBox::information(this, "Course added",
                             qs("Course " + course->code + " " + course->title +
                                " was added. Select it in the table to add its prerequisites."));
}

void AdminPage::changeCapacity() {
    QString code = selectedText(courseTable);
    if (code.isEmpty()) {
        showError(this, "Select a course in the table first.");
        return;
    }
    showResult(this, registration.changeCapacity(ss(code), capacityBox->value()));
    refresh();
}

void AdminPage::changeTeacher() {
    QString code = selectedText(courseTable);
    if (code.isEmpty()) {
        showError(this, "Select a course in the table first.");
        return;
    }
    std::string error;
    if (!university.setTeacher(ss(code), ss(comboCode(teacherBox)), error)) {
        showError(this, qs(error));
        return;
    }
    refresh();
    QMessageBox::information(this, "Teacher changed",
                             code + " is now taught by " + teacherBox->currentText() + ".");
}

void AdminPage::addPrerequisite() {
    QString code = selectedText(courseTable);
    if (code.isEmpty()) {
        showError(this, "Select a course in the table first.");
        return;
    }
    QString prerequisite = comboCode(prerequisiteBox);
    std::string error;
    if (!university.addPrerequisite(ss(code), ss(prerequisite), error)) {
        showError(this, qs(error));
        return;
    }
    refresh();
    QMessageBox::information(this, "Prerequisite added",
                             prerequisite + " is now a prerequisite of " + code + ".");
}

void AdminPage::addStudent() {
    std::string error;
    Student* student = university.addStudent(ss(newRegNo->text()), ss(newStudentName->text()), error);
    if (student == nullptr) {
        showError(this, qs(error));
        return;
    }
    newRegNo->clear();
    newStudentName->clear();
    refresh();
    QMessageBox::information(this, "Student added",
                             qs(student->name + " can now log in with " + student->regNo + "."));
}

void AdminPage::deleteStudent() {
    QString regNo = selectedText(studentTable);
    if (regNo.isEmpty()) {
        showError(this, "Select a student first.");
        return;
    }
    QString name = selectedText(studentTable, 1);
    if (!confirm(this, "Delete student",
                 QString("Delete %1 (%2)?\n\nThey are taken off every class list and waitlist, "
                         "and their record is removed. This cannot be undone.")
                     .arg(name, regNo))) {
        return;
    }
    showResult(this, registration.deleteStudent(ss(regNo)));
    refresh();
}

void AdminPage::addFaculty() {
    std::string error;
    User* user = university.addFaculty(ss(newUsername->text()), ss(newFacultyName->text()), error);
    if (user == nullptr) {
        showError(this, qs(error));
        return;
    }
    newUsername->clear();
    newFacultyName->clear();
    refresh();
    QMessageBox::information(this, "Faculty added",
                             qs(user->name + " can now log in as " + user->username + "."));
}

void AdminPage::deleteFaculty() {
    QString username = selectedText(facultyTable);
    if (username.isEmpty()) {
        showError(this, "Select a faculty member first.");
        return;
    }
    QString name = selectedText(facultyTable, 1);
    if (!confirm(this, "Delete faculty",
                 QString("Delete %1 (%2)? This cannot be undone.").arg(name, username))) {
        return;
    }
    std::string error;
    if (!university.removeFaculty(ss(username), error)) {
        showError(this, qs(error));
        return;
    }
    refresh();
    QMessageBox::information(this, "Faculty deleted", name + " was deleted.");
}

void AdminPage::checkCycles() {
    SinglyLinkedList<std::string> cycle;
    if (!planner.findCycle(cycle)) {
        cycleLabel->setText(QString("No cycles: every course can be completed. (%1 courses, "
                                    "%2 prerequisites checked.)")
                                .arg(university.courseCount())
                                .arg(university.prerequisites().getEdgeCount()));
        return;
    }
    QString loop;
    for (auto* node = cycle.getHead(); node != nullptr; node = node->next) {
        if (!loop.isEmpty()) loop += " needs ";
        loop += qs(node->data);
    }
    cycleLabel->setText("Cycle found: " + loop + ".");
}
