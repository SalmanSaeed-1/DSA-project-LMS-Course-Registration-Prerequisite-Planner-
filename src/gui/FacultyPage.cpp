#include "FacultyPage.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "GuiUtil.h"
#include "core/Course.h"
#include "core/Grades.h"
#include "core/Student.h"
#include "core/University.h"
#include "core/User.h"

using namespace gui;

FacultyPage::FacultyPage(University& university, User& teacher, QWidget* parent)
    : QWidget(parent),
      university(university),
      teacher(teacher),
      registration(university),
      reports(university) {
    courseBox = new QComboBox;
    for (auto* node = teacher.courses.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data);
        if (course != nullptr) {
            courseBox->addItem(qs(course->code + " - " + course->title), qs(course->code));
        }
    }
    QLabel* courseLabel = new QLabel("Your course:");
    QFont bold = courseLabel->font();
    bold.setBold(true);
    courseLabel->setFont(bold);
    QHBoxLayout* courseRow = new QHBoxLayout;
    courseRow->addWidget(courseLabel);
    courseRow->addWidget(courseBox, 1);

    QHBoxLayout* stats = new QHBoxLayout;
    stats->setSpacing(10);
    stats->addWidget(makeStat("Seats taken", seatsValue));
    stats->addWidget(makeStat("Waiting for a seat", waitingValue));
    stats->addWidget(makeStat("Credits", creditsValue));
    stats->addWidget(makeStat("Prerequisites", prerequisitesValue), 1);

    // Class list with its sort order.
    orderGroup = new QButtonGroup(this);
    QRadioButton* byRegistration = new QRadioButton("Registration order");
    QRadioButton* latestFirst = new QRadioButton("Latest first");
    QRadioButton* byName = new QRadioButton("Name (A to Z)");
    orderGroup->addButton(byRegistration, static_cast<int>(ClassListOrder::RegistrationOrder));
    orderGroup->addButton(latestFirst, static_cast<int>(ClassListOrder::LatestFirst));
    orderGroup->addButton(byName, static_cast<int>(ClassListOrder::Alphabetical));
    byRegistration->setChecked(true);
    QHBoxLayout* orderRow = new QHBoxLayout;
    orderRow->addWidget(new QLabel("Sort by:"));
    orderRow->addWidget(byRegistration);
    orderRow->addWidget(latestFirst);
    orderRow->addWidget(byName);
    orderRow->addStretch();

    classTable = makeTable({"#", "Reg. No", "Name", "CGPA", "Credits earned"});
    classEmpty = makeMuted("No student is registered for this course.");

    // Grade entry for the selected student.
    gradeBox = new QComboBox;
    for (int i = 0; i < GRADE_COUNT; i++) {   // the grade table (array)
        gradeBox->addItem(GRADE_TABLE[i].letter);
    }
    gradeButton = makeButton("Give grade", "primary");
    QHBoxLayout* gradeRow = new QHBoxLayout;
    gradeRow->addWidget(new QLabel("Grade:"));
    gradeRow->addWidget(gradeBox);
    gradeRow->addWidget(gradeButton);
    gradeRow->addStretch();

    QVBoxLayout* classLayout = new QVBoxLayout;
    classLayout->addLayout(orderRow);
    classLayout->addWidget(classTable, 1);
    classLayout->addWidget(classEmpty);
    classLayout->addLayout(gradeRow);
    classLayout->addWidget(makeMuted("A graded course moves to the student's transcript and the "
                                     "student leaves the class list. This cannot be undone."));

    waitTable = makeTable({"Place", "Reg. No", "Name"});
    waitEmpty = makeMuted("Nobody is waiting.");
    QVBoxLayout* waitLayout = new QVBoxLayout;
    waitLayout->addWidget(waitTable, 1);
    waitLayout->addWidget(waitEmpty);
    waitLayout->addStretch();

    QHBoxLayout* lists = new QHBoxLayout;
    lists->setSpacing(12);
    lists->addWidget(makeGroup("Class list", classLayout), 3);
    lists->addWidget(makeGroup("Waitlist (first in line at the top)", waitLayout), 2);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 16, 8);
    layout->addWidget(makeHint("<b>To give a grade:</b> choose your course, click a student in "
                               "the class list, pick the grade and press the blue button."));
    layout->addLayout(courseRow);
    layout->addLayout(stats);
    layout->addLayout(lists, 1);

    if (courseBox->count() == 0) {
        courseBox->setEnabled(false);
        courseBox->addItem("You are not teaching any course");
        gradeButton->setEnabled(false);
    }

    connect(courseBox, &QComboBox::currentIndexChanged, this, [this] { fillCourse(); });
    connect(orderGroup, &QButtonGroup::idClicked, this, [this] { fillCourse(); });
    connect(classTable, &QTableWidget::itemSelectionChanged, this,
            [this] { selectedStudentChanged(); });
    connect(gradeBox, &QComboBox::currentIndexChanged, this, [this] { selectedStudentChanged(); });
    connect(gradeButton, &QPushButton::clicked, this, [this] { enterGrade(); });
    fillCourse();
}

void FacultyPage::fillCourse() {
    clearRows(classTable);
    clearRows(waitTable);
    const Course* course = university.findCourse(ss(comboCode(courseBox)));
    if (course == nullptr) {
        seatsValue->setText("-");
        waitingValue->setText("-");
        creditsValue->setText("-");
        prerequisitesValue->setText("-");
        classEmpty->setText("You are not teaching any course.");
        classTable->hide();
        waitTable->hide();
        selectedStudentChanged();
        return;
    }
    seatsValue->setText(QString("%1 of %2").arg(course->seatsTaken()).arg(course->capacity));
    waitingValue->setText(QString::number(course->waitlist.size()));
    creditsValue->setText(QString::number(course->credits));
    prerequisitesValue->setText(prerequisitesText(university, *course));

    SinglyLinkedList<const Student*> students;
    std::string error;
    auto order = static_cast<ClassListOrder>(orderGroup->checkedId());
    reports.classList(course->code, order, students, error);
    int position = 1;
    for (auto* node = students.getHead(); node != nullptr; node = node->next, position++) {
        const Student* student = node->data;
        addRow(classTable, {QString::number(position), qs(student->regNo), qs(student->name),
                            student->transcript.isEmpty() ? QString("-")
                                                          : number(student->cgpa()),
                            QString::number(student->creditsEarned())});
    }
    fitColumns(classTable);
    classTable->setVisible(classTable->rowCount() > 0);
    classEmpty->setVisible(classTable->rowCount() == 0);

    position = 1;
    for (auto* node = course->waitlist.getFront(); node != nullptr; node = node->next, position++) {
        const Student* student = university.findStudent(node->data);
        addRow(waitTable, {QString::number(position), qs(node->data),
                           student != nullptr ? qs(student->name) : QString()});
    }
    fitColumns(waitTable);
    waitTable->setVisible(waitTable->rowCount() > 0);
    waitEmpty->setVisible(waitTable->rowCount() == 0);
    selectedStudentChanged();
}

void FacultyPage::selectedStudentChanged() {
    QString name = selectedText(classTable, 2);
    if (name.isEmpty()) {
        gradeButton->setText("Click a student first");
        gradeButton->setEnabled(false);
        return;
    }
    gradeButton->setText(QString("Give %1 to %2").arg(gradeBox->currentText(), name));
    gradeButton->setEnabled(true);
}

void FacultyPage::enterGrade() {
    QString code = comboCode(courseBox);
    QString regNo = selectedText(classTable, 1);
    if (regNo.isEmpty()) {
        showError(this, "Click a student in the class list first.");
        return;
    }
    QString name = selectedText(classTable, 2);
    QString grade = gradeBox->currentText();
    if (!confirm(this, "Give grade",
                 QString("Give %1 the grade %2 in %3?\n\nThe course moves to the student's "
                         "transcript and they leave the class list. This cannot be undone.")
                     .arg(name + " (" + regNo + ")", grade, code))) {
        return;
    }
    ActionResult result = registration.enterGrade(teacher.username, ss(code), ss(regNo), ss(grade));
    fillCourse();
    showResult(this, result);
}
