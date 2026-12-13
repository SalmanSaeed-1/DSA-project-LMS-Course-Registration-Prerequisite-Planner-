#include "AdminPage.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "GuiUtil.h"
#include "core/Course.h"
#include "core/Password.h"
#include "core/Student.h"
#include "core/TextUtil.h"
#include "core/University.h"
#include "core/User.h"
#include "ds/BST.h"

using namespace gui;

namespace {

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

// A hint on the left and the main button of the tab on the right.
QHBoxLayout* topRow(const QString& hint, QPushButton* button) {
    QHBoxLayout* row = new QHBoxLayout;
    row->addWidget(makeHint(hint), 1);
    row->addWidget(button, 0, Qt::AlignVCenter);
    return row;
}

QLabel* boldLabel(const QString& text) {
    QLabel* label = new QLabel(text);
    QFont font = label->font();
    font.setBold(true);
    label->setFont(font);
    return label;
}

// OK / Cancel for a form dialog; OK is the blue main button.
QDialogButtonBox* dialogButtons(QDialog& dialog, const QString& okText) {
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QPushButton* ok = buttons->button(QDialogButtonBox::Ok);
    ok->setText(okText);
    ok->setProperty("kind", "primary");
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    return buttons;
}

// A password typed by the admin. It is shown, not hidden with dots, because
// the admin has to tell it to the person.
QLineEdit* makePasswordField() {
    QLineEdit* field = new QLineEdit;
    field->setPlaceholderText("4 to 30 characters, no spaces");
    return field;
}

// Fill `dialog` with one field for a new password for `who`; returns the field.
QLineEdit* buildPasswordDialog(QDialog& dialog, const QString& who) {
    dialog.setWindowTitle("New password");
    QLineEdit* password = makePasswordField();
    QFormLayout* form = new QFormLayout;
    form->addRow("New password", password);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(makeMuted("Type a new password for " + who + " and tell them what it is. "
                                "Their old password stops working."));
    layout->addLayout(form);
    layout->addWidget(dialogButtons(dialog, "Save password"));
    dialog.setMinimumWidth(420);
    return password;
}

// A table page of the Reports tab: hint above, table below.
QWidget* reportPage(const QString& hint, QTableWidget* table, QLabel* empty = nullptr) {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 10, 0, 0);
    layout->addWidget(makeHint(hint));
    layout->addWidget(table, 1);
    if (empty != nullptr) layout->addWidget(empty);
    return page;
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
    layout->setContentsMargins(16, 8, 16, 8);
    layout->addWidget(tabs);
    refresh();
}

// ---------------------------------------------------------------------------
// Tabs
// ---------------------------------------------------------------------------

QWidget* AdminPage::buildCoursesTab() {
    QPushButton* addButton = makeButton("+  Add a new course", "primary");

    courseSearch = new QLineEdit;
    courseSearch->setPlaceholderText("Search by department or code, e.g. CS, AI or MT2");
    courseSearch->setClearButtonEnabled(true);
    courseCount = makeMuted();
    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Find a course:"));
    searchRow->addWidget(courseSearch, 1);
    searchRow->addWidget(courseCount);

    courseTable = makeTable(
        {"Code", "Title", "Credits", "Seats", "Waitlist", "Teacher", "Prerequisites"});

    // Panel for the selected course.
    selectedTitle = makeTitle();
    selectedInfo = makeMuted();

    capacityBox = new QSpinBox;
    capacityBox->setRange(1, 500);
    QPushButton* capacityButton = makeButton("Save");
    QHBoxLayout* capacityRow = new QHBoxLayout;
    capacityRow->addWidget(capacityBox, 1);
    capacityRow->addWidget(capacityButton);

    teacherBox = new QComboBox;
    QPushButton* teacherButton = makeButton("Change");
    QHBoxLayout* teacherRow = new QHBoxLayout;
    teacherRow->addWidget(teacherBox, 1);
    teacherRow->addWidget(teacherButton);

    prerequisiteBox = new QComboBox;
    QPushButton* prerequisiteButton = makeButton("Add");
    QHBoxLayout* prerequisiteRow = new QHBoxLayout;
    prerequisiteRow->addWidget(prerequisiteBox, 1);
    prerequisiteRow->addWidget(prerequisiteButton);

    editBox = new QWidget;
    QVBoxLayout* editLayout = new QVBoxLayout(editBox);
    editLayout->setContentsMargins(0, 6, 0, 0);
    editLayout->addWidget(boldLabel("Number of seats"));
    editLayout->addLayout(capacityRow);
    editLayout->addWidget(makeMuted("More seats move waiting students in automatically."));
    editLayout->addSpacing(8);
    editLayout->addWidget(boldLabel("Teacher"));
    editLayout->addLayout(teacherRow);
    editLayout->addSpacing(8);
    editLayout->addWidget(boldLabel("Add a prerequisite"));
    editLayout->addLayout(prerequisiteRow);
    editLayout->addWidget(makeMuted("A prerequisite that would create a loop is refused."));

    QVBoxLayout* panelLayout = new QVBoxLayout;
    panelLayout->setContentsMargins(16, 14, 16, 14);
    panelLayout->addWidget(selectedTitle);
    panelLayout->addWidget(selectedInfo);
    panelLayout->addWidget(editBox);
    panelLayout->addStretch();
    QFrame* panel = makeCard(panelLayout);
    panel->setFixedWidth(340);

    QHBoxLayout* body = new QHBoxLayout;
    body->setSpacing(12);
    body->addWidget(courseTable, 1);
    body->addWidget(panel);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->addLayout(topRow("Click a course to change its seats, its teacher or its "
                             "prerequisites in the panel on the right.",
                             addButton));
    layout->addLayout(searchRow);
    layout->addLayout(body, 1);

    connect(courseSearch, &QLineEdit::textChanged, this, [this] { fillCourses(); });
    connect(courseTable, &QTableWidget::itemSelectionChanged, this,
            [this] { selectedCourseChanged(); });
    connect(addButton, &QPushButton::clicked, this, [this] { addCourse(); });
    connect(capacityButton, &QPushButton::clicked, this, [this] { changeCapacity(); });
    connect(teacherButton, &QPushButton::clicked, this, [this] { changeTeacher(); });
    connect(prerequisiteButton, &QPushButton::clicked, this, [this] { addPrerequisite(); });
    return tab;
}

QWidget* AdminPage::buildStudentsTab() {
    QPushButton* addButton = makeButton("+  Add a student", "primary");
    studentTable = makeTable({"Reg. No", "Name", "CGPA", "Credits earned", "Credits this semester",
                              "Courses", "Waitlists"});
    studentPasswordButton = makeButton("New password");
    deleteStudentButton = makeButton("Delete", "danger");

    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(studentPasswordButton);
    bottom->addWidget(deleteStudentButton);
    bottom->addStretch();

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->addLayout(topRow("Students log in with their registration number and password. "
                             "Click a student to give them a new password or to delete them "
                             "with the buttons below.",
                             addButton));
    layout->addWidget(studentTable, 1);
    layout->addLayout(bottom);

    connect(studentTable, &QTableWidget::itemSelectionChanged, this,
            [this] { selectedStudentChanged(); });
    connect(addButton, &QPushButton::clicked, this, [this] { addStudent(); });
    connect(studentPasswordButton, &QPushButton::clicked, this, [this] { newStudentPassword(); });
    connect(deleteStudentButton, &QPushButton::clicked, this, [this] { deleteStudent(); });
    return tab;
}

QWidget* AdminPage::buildFacultyTab() {
    QPushButton* addButton = makeButton("+  Add a faculty member", "primary");
    facultyTable = makeTable({"Username", "Name", "Teaches"});
    facultyPasswordButton = makeButton("New password");
    deleteFacultyButton = makeButton("Delete", "danger");

    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(facultyPasswordButton);
    bottom->addWidget(deleteFacultyButton);
    bottom->addStretch();

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->addLayout(topRow("Faculty log in with their username and password. A teacher can "
                             "only be deleted once their courses have another teacher "
                             "(Courses tab).",
                             addButton));
    layout->addWidget(facultyTable, 1);
    layout->addLayout(bottom);

    connect(facultyTable, &QTableWidget::itemSelectionChanged, this,
            [this] { selectedFacultyChanged(); });
    connect(addButton, &QPushButton::clicked, this, [this] { addFaculty(); });
    connect(facultyPasswordButton, &QPushButton::clicked, this, [this] { newFacultyPassword(); });
    connect(deleteFacultyButton, &QPushButton::clicked, this, [this] { deleteFaculty(); });
    return tab;
}

QWidget* AdminPage::buildReportsTab() {
    meritTable = makeTable({"Rank", "Reg. No", "Name", "CGPA", "Credits earned"});
    demandTable = makeTable({"#", "Code", "Title", "Registered", "Waiting", "Demand", "Seats"});
    fullTable = makeTable({"Code", "Title", "Seats", "Waiting", "Teacher"});
    fullEmpty = makeMuted("No course is full.");

    QTabWidget* inner = new QTabWidget;
    inner->addTab(reportPage("Students by CGPA, highest first (merge sort). Students with the "
                             "same CGPA share a rank; students without grades are not ranked.",
                             meritTable),
                  "Merit list");
    inner->addTab(reportPage("Courses by demand = registered + waiting students, highest first "
                             "(insertion sort).",
                             demandTable),
                  "Most demanded courses");
    inner->addTab(reportPage("Courses with no free seat. Adding seats in the Courses tab moves "
                             "waiting students in.",
                             fullTable, fullEmpty),
                  "Full sections");

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 8, 0, 0);
    layout->addWidget(inner);
    return tab;
}

QWidget* AdminPage::buildGraphTab() {
    // Impact of failing (BFS).
    impactBox = new QComboBox;
    impactLabel = makeMessage();
    impactTable = makeTable({"Course", "Title", "Steps away"});
    QHBoxLayout* impactRow = new QHBoxLayout;
    impactRow->addWidget(new QLabel("If a student fails"));
    impactRow->addWidget(impactBox, 1);
    QWidget* impactPage = new QWidget;
    QVBoxLayout* impactLayout = new QVBoxLayout(impactPage);
    impactLayout->setContentsMargins(0, 10, 0, 0);
    impactLayout->addWidget(makeHint("Pick a course to see every course that gets delayed when a "
                                     "student fails it (breadth-first search). \"Steps away\" "
                                     "is how many prerequisites lie in between."));
    impactLayout->addLayout(impactRow);
    impactLayout->addWidget(impactLabel);
    impactLayout->addWidget(impactTable, 1);

    // Prerequisite tree (DFS).
    treeBox = new QComboBox;
    treeView = makeTree({"Course", "Title"});
    QHBoxLayout* treeRow = new QHBoxLayout;
    treeRow->addWidget(new QLabel("Course"));
    treeRow->addWidget(treeBox, 1);
    QWidget* treePage = new QWidget;
    QVBoxLayout* treeLayout = new QVBoxLayout(treePage);
    treeLayout->setContentsMargins(0, 10, 0, 0);
    treeLayout->addWidget(makeHint("Everything a course needs, directly and indirectly "
                                   "(depth-first search)."));
    treeLayout->addLayout(treeRow);
    treeLayout->addWidget(treeView, 1);

    // Curriculum order (DFS topological sort).
    curriculumTable = makeTable({"#", "Code", "Title", "Prerequisites"});
    QWidget* curriculumPage = reportPage("Every course comes after all of its prerequisites "
                                         "(DFS topological sort).",
                                         curriculumTable);

    // Cycle check (DFS).
    QPushButton* cycleButton = makeButton("Check for cycles", "primary");
    cycleLabel = makeMessage();
    setMessage(cycleLabel, "Press the button to check every prerequisite chain.", Tone::Neutral);
    QHBoxLayout* cycleRow = new QHBoxLayout;
    cycleRow->addWidget(cycleButton);
    cycleRow->addStretch();
    QWidget* cyclePage = new QWidget;
    QVBoxLayout* cycleLayout = new QVBoxLayout(cyclePage);
    cycleLayout->setContentsMargins(0, 10, 0, 0);
    cycleLayout->addWidget(makeHint("A cycle (A needs B and B needs A) would make courses "
                                    "impossible to finish. The check uses a depth-first search. "
                                    "Adding a prerequisite that would create one is already "
                                    "refused."));
    cycleLayout->addLayout(cycleRow);
    cycleLayout->addWidget(cycleLabel);
    cycleLayout->addStretch();

    QTabWidget* inner = new QTabWidget;
    inner->addTab(impactPage, "Impact of failing");
    inner->addTab(treePage, "Prerequisite tree");
    inner->addTab(curriculumPage, "Curriculum order");
    inner->addTab(cyclePage, "Cycle check");

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 8, 0, 0);
    layout->addWidget(inner);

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
    fillFacultyCombo(teacherBox, university);
}

void AdminPage::fillCourses() {
    QString keep = selectedText(courseTable);
    {
        QSignalBlocker block(courseTable);
        clearRows(courseTable);
        SinglyLinkedList<Course*> courses;
        std::string prefix = toUpper(ss(courseSearch->text()));
        if (prefix.empty()) {
            university.catalogue().inOrder(courses);                // BST in-order: by code
        } else {
            university.catalogue().prefixSearch(prefix, courses);   // BST prefix search
        }
        courseCount->setText(courses.size() == 1 ? QString("1 course")
                                                 : QString("%1 courses").arg(courses.size()));
        for (auto* node = courses.getHead(); node != nullptr; node = node->next) {
            const Course& course = *node->data;
            addRow(courseTable, {qs(course.code), qs(course.title), QString::number(course.credits),
                                 seatsText(course), QString::number(course.waitlist.size()),
                                 teacherName(university, course),
                                 prerequisitesText(university, course)});
            if (course.isFull()) {
                setCellTone(courseTable->item(courseTable->rowCount() - 1, 3), Tone::Warn);
            }
        }
        fitColumns(courseTable);
        selectRowWithText(courseTable, keep);
    }
    selectedCourseChanged();
}

void AdminPage::selectedCourseChanged() {
    const Course* course = university.findCourse(ss(selectedText(courseTable)));
    if (course == nullptr) {
        selectedTitle->setText("No course selected");
        selectedInfo->setText("Click a course in the table to change it.");
        editBox->hide();
        return;
    }
    selectedTitle->setText(qs(course->code + "  " + course->title));
    selectedInfo->setText(QString("%1 credits. %2 of %3 seats taken, %4 waiting.")
                              .arg(course->credits)
                              .arg(course->seatsTaken())
                              .arg(course->capacity)
                              .arg(course->waitlist.size()));
    capacityBox->setValue(course->capacity);
    int index = teacherBox->findData(qs(course->teacher));
    if (index >= 0) teacherBox->setCurrentIndex(index);
    editBox->show();
}

void AdminPage::fillStudents() {
    QString keep = selectedText(studentTable);
    {
        QSignalBlocker block(studentTable);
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
        selectRowWithText(studentTable, keep);
    }
    selectedStudentChanged();
}

void AdminPage::selectedStudentChanged() {
    QString name = selectedText(studentTable, 1);
    studentPasswordButton->setEnabled(!name.isEmpty());
    studentPasswordButton->setText(name.isEmpty() ? QString("New password")
                                                  : "New password for " + name);
    deleteStudentButton->setEnabled(!name.isEmpty());
    deleteStudentButton->setText(name.isEmpty() ? QString("Delete (click a student first)")
                                                : "Delete " + name);
}

void AdminPage::fillFaculty() {
    QString keep = selectedText(facultyTable);
    {
        QSignalBlocker block(facultyTable);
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
                                  courses.isEmpty() ? QString("No courses") : courses});
        }
        fitColumns(facultyTable);
        selectRowWithText(facultyTable, keep);
    }
    selectedFacultyChanged();
}

void AdminPage::selectedFacultyChanged() {
    QString name = selectedText(facultyTable, 1);
    facultyPasswordButton->setEnabled(!name.isEmpty());
    facultyPasswordButton->setText(name.isEmpty() ? QString("New password")
                                                  : "New password for " + name);
    deleteFacultyButton->setEnabled(!name.isEmpty());
    deleteFacultyButton->setText(name.isEmpty() ? QString("Delete (click a faculty member first)")
                                                : "Delete " + name);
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
        if (entry.rank <= 3) {
            setCellTone(meritTable->item(meritTable->rowCount() - 1, 0), Tone::Good);
        }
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
        addRow(fullTable, {qs(course.code), qs(course.title), seatsText(course),
                           QString::number(node->data.waiting), teacherName(university, course)});
    }
    fitColumns(fullTable);
    fullTable->setVisible(fullTable->rowCount() > 0);
    fullEmpty->setVisible(fullTable->rowCount() == 0);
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
        setMessage(impactLabel, qs(error), Tone::Bad);
        return;
    }
    setMessage(impactLabel, qs(report.message), report.delayed.isEmpty() ? Tone::Good : Tone::Warn);
    for (auto* node = report.delayed.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data.code);
        addRow(impactTable, {qs(node->data.code),
                             course != nullptr ? qs(course->title) : QString(),
                             QString::number(node->data.steps)});
    }
    fitColumns(impactTable);
    impactTable->setVisible(impactTable->rowCount() > 0);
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
    QDialog dialog(this);
    dialog.setWindowTitle("Add a new course");
    QLineEdit* code = new QLineEdit;
    code->setPlaceholderText("e.g. CS341");
    QLineEdit* title = new QLineEdit;
    title->setPlaceholderText("e.g. Compiler Construction");
    QSpinBox* credits = new QSpinBox;
    credits->setRange(1, 6);
    credits->setValue(3);
    QSpinBox* seats = new QSpinBox;
    seats->setRange(1, 500);
    seats->setValue(40);
    QComboBox* teacher = new QComboBox;
    fillFacultyCombo(teacher, university);

    QFormLayout* form = new QFormLayout;
    form->addRow("Code", code);
    form->addRow("Title", title);
    form->addRow("Credits", credits);
    form->addRow("Seats", seats);
    form->addRow("Teacher", teacher);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(makeMuted("After adding it, select the course in the table to give it "
                                "prerequisites."));
    layout->addLayout(form);
    layout->addWidget(dialogButtons(dialog, "Add course"));
    dialog.setMinimumWidth(440);

    while (dialog.exec() == QDialog::Accepted) {
        std::string error;
        Course* course = university.addCourse(ss(code->text()), ss(title->text()), credits->value(),
                                              seats->value(), ss(comboCode(teacher)), error);
        if (course != nullptr) {
            courseSearch->clear();   // so the new course is in the table
            refresh();
            selectRowWithText(courseTable, qs(course->code));
            showInfo(this, "Course added",
                     qs("Course " + course->code + " " + course->title + " was added. It is "
                        "selected in the table, so you can add its prerequisites now."));
            return;
        }
        showError(&dialog, qs(error));
    }
}

void AdminPage::changeCapacity() {
    QString code = selectedText(courseTable);
    if (code.isEmpty()) {
        return;
    }
    ActionResult result = registration.changeCapacity(ss(code), capacityBox->value());
    refresh();
    showResult(this, result);
}

void AdminPage::changeTeacher() {
    QString code = selectedText(courseTable);
    if (code.isEmpty()) {
        return;
    }
    std::string error;
    if (!university.setTeacher(ss(code), ss(comboCode(teacherBox)), error)) {
        showError(this, qs(error));
        return;
    }
    QString teacher = teacherBox->currentText();
    refresh();
    showInfo(this, "Teacher changed", code + " is now taught by " + teacher + ".");
}

void AdminPage::addPrerequisite() {
    QString code = selectedText(courseTable);
    if (code.isEmpty()) {
        return;
    }
    QString prerequisite = comboCode(prerequisiteBox);
    std::string error;
    if (!university.addPrerequisite(ss(code), ss(prerequisite), error)) {
        showError(this, qs(error));
        return;
    }
    refresh();
    showInfo(this, "Prerequisite added", prerequisite + " is now a prerequisite of " + code + ".");
}

void AdminPage::addStudent() {
    QDialog dialog(this);
    dialog.setWindowTitle("Add a student");
    QLineEdit* regNo = new QLineEdit;
    regNo->setPlaceholderText("e.g. 2024104");
    QLineEdit* name = new QLineEdit;
    name->setPlaceholderText("Full name");
    QLineEdit* password = makePasswordField();
    QFormLayout* form = new QFormLayout;
    form->addRow("Registration number", regNo);
    form->addRow("Name", name);
    form->addRow("Password", password);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(makeMuted("The student logs in with this registration number and "
                                "password. Tell them the password."));
    layout->addLayout(form);
    layout->addWidget(dialogButtons(dialog, "Add student"));
    dialog.setMinimumWidth(420);

    while (dialog.exec() == QDialog::Accepted) {
        // The password is checked first so a bad one adds nobody.
        std::string error;
        if (!isValidPassword(ss(password->text()), error)) {
            showError(&dialog, qs(error));
            continue;
        }
        Student* student = university.addStudent(ss(regNo->text()), ss(name->text()), error);
        if (student != nullptr) {
            university.setStudentPassword(student->regNo, ss(password->text()), error);
            refresh();
            selectRowWithText(studentTable, qs(student->regNo));
            showInfo(this, "Student added",
                     qs(student->name + " can now log in with " + student->regNo +
                        " and the password you typed."));
            return;
        }
        showError(&dialog, qs(error));
    }
}

void AdminPage::newStudentPassword() {
    QString regNo = selectedText(studentTable);
    if (regNo.isEmpty()) {
        return;
    }
    QString name = selectedText(studentTable, 1);
    QDialog dialog(this);
    QLineEdit* password = buildPasswordDialog(dialog, name);
    while (dialog.exec() == QDialog::Accepted) {
        std::string error;
        if (university.setStudentPassword(ss(regNo), ss(password->text()), error)) {
            showInfo(this, "Password changed",
                     name + " now logs in with " + regNo + " and the new password.");
            return;
        }
        showError(&dialog, qs(error));
    }
}

void AdminPage::deleteStudent() {
    QString regNo = selectedText(studentTable);
    if (regNo.isEmpty()) {
        return;
    }
    QString name = selectedText(studentTable, 1);
    if (!confirm(this, "Delete student",
                 QString("Delete %1 (%2)?\n\nThey are taken off every class list and waitlist, "
                         "and their record is removed. This cannot be undone.")
                     .arg(name, regNo))) {
        return;
    }
    ActionResult result = registration.deleteStudent(ss(regNo));
    refresh();
    showResult(this, result);
}

void AdminPage::addFaculty() {
    QDialog dialog(this);
    dialog.setWindowTitle("Add a faculty member");
    QLineEdit* username = new QLineEdit;
    username->setPlaceholderText("e.g. dr.khan");
    QLineEdit* name = new QLineEdit;
    name->setPlaceholderText("e.g. Dr. Imran Khan");
    QLineEdit* password = makePasswordField();
    QFormLayout* form = new QFormLayout;
    form->addRow("Username", username);
    form->addRow("Name", name);
    form->addRow("Password", password);

    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addWidget(makeMuted("The teacher logs in with this username and password. Give "
                                "them courses in the Courses tab."));
    layout->addLayout(form);
    layout->addWidget(dialogButtons(dialog, "Add faculty member"));
    dialog.setMinimumWidth(420);

    while (dialog.exec() == QDialog::Accepted) {
        // The password is checked first so a bad one adds nobody.
        std::string error;
        if (!isValidPassword(ss(password->text()), error)) {
            showError(&dialog, qs(error));
            continue;
        }
        User* user = university.addFaculty(ss(username->text()), ss(name->text()), error);
        if (user != nullptr) {
            university.setUserPassword(user->username, ss(password->text()), error);
            refresh();
            selectRowWithText(facultyTable, qs(user->username));
            showInfo(this, "Faculty added",
                     qs(user->name + " can now log in as " + user->username +
                        " with the password you typed."));
            return;
        }
        showError(&dialog, qs(error));
    }
}

void AdminPage::newFacultyPassword() {
    QString username = selectedText(facultyTable);
    if (username.isEmpty()) {
        return;
    }
    QString name = selectedText(facultyTable, 1);
    QDialog dialog(this);
    QLineEdit* password = buildPasswordDialog(dialog, name);
    while (dialog.exec() == QDialog::Accepted) {
        std::string error;
        if (university.setUserPassword(ss(username), ss(password->text()), error)) {
            showInfo(this, "Password changed",
                     name + " now logs in as " + username + " with the new password.");
            return;
        }
        showError(&dialog, qs(error));
    }
}

void AdminPage::deleteFaculty() {
    QString username = selectedText(facultyTable);
    if (username.isEmpty()) {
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
    showInfo(this, "Faculty deleted", name + " was deleted.");
}

void AdminPage::checkCycles() {
    SinglyLinkedList<std::string> cycle;
    if (!planner.findCycle(cycle)) {
        setMessage(cycleLabel,
                   QString("No cycles: every course can be completed (%1 courses, %2 "
                           "prerequisites checked).")
                       .arg(university.courseCount())
                       .arg(university.prerequisites().getEdgeCount()),
                   Tone::Good);
        return;
    }
    QString loop;
    for (auto* node = cycle.getHead(); node != nullptr; node = node->next) {
        if (!loop.isEmpty()) loop += " needs ";
        loop += qs(node->data);
    }
    setMessage(cycleLabel, "Cycle found: " + loop + ".", Tone::Bad);
}
