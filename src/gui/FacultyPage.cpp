#include "FacultyPage.h"

#include <QButtonGroup>
#include <QComboBox>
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
    courseInfo = makeNote();

    orderGroup = new QButtonGroup(this);
    QRadioButton* byRegistration = new QRadioButton("Registration order");
    QRadioButton* latestFirst = new QRadioButton("Latest first");
    QRadioButton* byName = new QRadioButton("Alphabetical");
    orderGroup->addButton(byRegistration, static_cast<int>(ClassListOrder::RegistrationOrder));
    orderGroup->addButton(latestFirst, static_cast<int>(ClassListOrder::LatestFirst));
    orderGroup->addButton(byName, static_cast<int>(ClassListOrder::Alphabetical));
    byRegistration->setChecked(true);

    classTable = makeTable({"#", "Reg. No", "Name", "CGPA", "Credits earned"});
    waitTable = makeTable({"Position", "Reg. No", "Name"});

    gradeBox = new QComboBox;
    for (int i = 0; i < GRADE_COUNT; i++) {   // the grade table (array)
        gradeBox->addItem(GRADE_TABLE[i].letter);
    }
    QPushButton* gradeButton = new QPushButton("Enter grade for selected student");

    QHBoxLayout* courseRow = new QHBoxLayout;
    courseRow->addWidget(new QLabel("Course:"));
    courseRow->addWidget(courseBox, 1);

    QHBoxLayout* orderRow = new QHBoxLayout;
    orderRow->addWidget(new QLabel("Show:"));
    orderRow->addWidget(byRegistration);
    orderRow->addWidget(latestFirst);
    orderRow->addWidget(byName);
    orderRow->addStretch();

    QHBoxLayout* gradeRow = new QHBoxLayout;
    gradeRow->addWidget(new QLabel("Grade:"));
    gradeRow->addWidget(gradeBox);
    gradeRow->addWidget(gradeButton);
    gradeRow->addStretch();

    QVBoxLayout* classLayout = new QVBoxLayout;
    classLayout->addLayout(orderRow);
    classLayout->addWidget(classTable);
    classLayout->addLayout(gradeRow);
    classLayout->addWidget(makeNote("Entering a grade moves the course to the student's "
                                    "transcript and takes them off the class list."));

    QVBoxLayout* waitLayout = new QVBoxLayout;
    waitLayout->addWidget(waitTable);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addLayout(courseRow);
    layout->addWidget(courseInfo);
    layout->addWidget(makeGroup("Class list", classLayout), 3);
    layout->addWidget(makeGroup("Waitlist (first in line first)", waitLayout), 1);

    if (courseBox->count() == 0) {
        courseInfo->setText("You are not teaching any course.");
        gradeButton->setEnabled(false);
    }

    connect(courseBox, &QComboBox::currentIndexChanged, this, [this] { fillCourse(); });
    connect(orderGroup, &QButtonGroup::idClicked, this, [this] { fillCourse(); });
    connect(gradeButton, &QPushButton::clicked, this, [this] { enterGrade(); });
    fillCourse();
}

void FacultyPage::fillCourse() {
    clearRows(classTable);
    clearRows(waitTable);
    const Course* course = university.findCourse(ss(comboCode(courseBox)));
    if (course == nullptr) {
        return;
    }
    courseInfo->setText(QString("%1 %2: %3 credits, %4 seats taken, %5 on the waitlist. "
                                "Prerequisites: %6.")
                            .arg(qs(course->code), qs(course->title))
                            .arg(course->credits)
                            .arg(seatsText(*course))
                            .arg(course->waitlist.size())
                            .arg(prerequisitesText(university, *course)));

    SinglyLinkedList<const Student*> students;
    std::string error;
    auto order = static_cast<ClassListOrder>(orderGroup->checkedId());
    reports.classList(course->code, order, students, error);
    int position = 1;
    for (auto* node = students.getHead(); node != nullptr; node = node->next, position++) {
        const Student* student = node->data;
        addRow(classTable, {QString::number(position), qs(student->regNo), qs(student->name),
                            number(student->cgpa()), QString::number(student->creditsEarned())});
    }
    fitColumns(classTable);

    position = 1;
    for (auto* node = course->waitlist.getFront(); node != nullptr; node = node->next, position++) {
        const Student* student = university.findStudent(node->data);
        addRow(waitTable, {QString::number(position), qs(node->data),
                           student != nullptr ? qs(student->name) : QString()});
    }
    fitColumns(waitTable);
}

void FacultyPage::enterGrade() {
    QString code = comboCode(courseBox);
    QString regNo = selectedText(classTable, 1);
    if (regNo.isEmpty()) {
        showError(this, "Select a student in the class list first.");
        return;
    }
    QString name = selectedText(classTable, 2);
    QString grade = gradeBox->currentText();
    if (!confirm(this, "Enter grade",
                 QString("Give %1 the grade %2 in %3?\n\nThe course moves to the student's "
                         "transcript and they leave the class list. This cannot be undone.")
                     .arg(name + " (" + regNo + ")", grade, code))) {
        return;
    }
    showResult(this, registration.enterGrade(teacher.username, ss(code), ss(regNo), ss(grade)));
    fillCourse();
}
