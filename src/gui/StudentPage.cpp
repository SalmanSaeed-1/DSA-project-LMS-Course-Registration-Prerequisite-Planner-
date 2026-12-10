#include "StudentPage.h"

#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QFont>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSize>
#include <QTabWidget>
#include <QTableWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "core/Course.h"
#include "core/Grades.h"
#include "core/Student.h"
#include "core/TextUtil.h"
#include "core/University.h"

using namespace gui;

namespace {

QString joinList(const SinglyLinkedList<std::string>& list) {
    QString text;
    for (auto* node = list.getHead(); node != nullptr; node = node->next) {
        if (!text.isEmpty()) text += ", ";
        text += qs(node->data);
    }
    return text;
}

// One "label: value" line of the course details panel.
QString factRow(const QString& label, const QString& value) {
    return QString("<tr><td style='color:#64748B; padding:3px 14px 3px 0;'>%1</td>"
                   "<td style='padding:3px 0;'>%2</td></tr>")
        .arg(label, value);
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
    // Summary cards and the undo button.
    undoButton = makeButton("Undo my last change");
    undoButton->setToolTip("Takes back your last register, drop, join-waitlist or leave-waitlist");

    QHBoxLayout* header = new QHBoxLayout;
    header->setSpacing(10);
    header->addWidget(makeStat("CGPA", cgpaValue));
    header->addWidget(makeStat("Credits earned", earnedValue));
    header->addWidget(makeStat("This semester (max 18)", semesterValue));
    header->addWidget(makeStat("Waiting for a seat", waitingValue));
    header->addStretch();
    header->addWidget(undoButton, 0, Qt::AlignBottom);

    tabs = new QTabWidget;
    tabs->addTab(buildCatalogueTab(), "Register for courses");
    tabs->addTab(buildMyCoursesTab(), "My courses");
    tabs->addTab(buildTranscriptTab(), "Transcript");
    plannerTab = buildPlannerTab();
    tabs->addTab(plannerTab, "Degree planner");

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 12, 16, 8);
    layout->addLayout(header);
    layout->addWidget(tabs, 1);

    connect(undoButton, &QPushButton::clicked, this, [this] { undo(); });
    refresh();
}

// ---------------------------------------------------------------------------
// Tabs
// ---------------------------------------------------------------------------

QWidget* StudentPage::buildCatalogueTab() {
    QLabel* hint = makeHint(
        "<b>How to register:</b> click a course in the list, then use the button in the panel "
        "on the right. The <b>Status</b> column tells you at a glance: "
        "<span style='color:#15803D'><b>green</b></span> you can register, "
        "<span style='color:#B45309'><b>amber</b></span> full, you can join the waitlist, "
        "<span style='color:#B91C1C'><b>red</b></span> not yet, "
        "<span style='color:#1D4ED8'><b>blue</b></span> already yours.");

    searchField = new QLineEdit;
    searchField->setPlaceholderText("Search by department or code, e.g. CS, AI or MT2");
    searchField->setClearButtonEnabled(true);
    catalogueCount = makeMuted();
    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->addWidget(new QLabel("Find a course:"));
    searchRow->addWidget(searchField, 1);
    searchRow->addWidget(catalogueCount);

    catalogueTable = makeTable({"Code", "Title", "Credits", "Seats", "Teacher", "Status"});

    // Details of the selected course, with what the student can do.
    detailTitle = makeTitle();
    detailInfo = makeMuted();
    detailFacts = new QLabel;
    detailFacts->setTextFormat(Qt::RichText);
    detailMessage = makeMessage();
    actionButton = makeButton("Register for this course", "primary");
    actionButton->setMinimumHeight(36);
    treeButton = makeButton("See its prerequisite tree");

    QVBoxLayout* panelLayout = new QVBoxLayout;
    panelLayout->setContentsMargins(16, 14, 16, 14);
    panelLayout->setSpacing(8);
    panelLayout->addWidget(detailTitle);
    panelLayout->addWidget(detailInfo);
    panelLayout->addWidget(detailFacts);
    panelLayout->addWidget(detailMessage);
    panelLayout->addStretch();
    panelLayout->addWidget(actionButton);
    panelLayout->addWidget(treeButton);
    QFrame* panel = makeCard(panelLayout);
    panel->setFixedWidth(330);

    QHBoxLayout* body = new QHBoxLayout;
    body->setSpacing(12);
    body->addWidget(catalogueTable, 1);
    body->addWidget(panel);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->addWidget(hint);
    layout->addLayout(searchRow);
    layout->addLayout(body, 1);

    connect(searchField, &QLineEdit::textChanged, this, [this] { fillCatalogue(); });
    connect(catalogueTable, &QTableWidget::itemSelectionChanged, this,
            [this] { showSelectedCourse(); });
    connect(actionButton, &QPushButton::clicked, this, [this] { courseAction(); });
    connect(treeButton, &QPushButton::clicked, this,
            [this] { showTreeOf(selectedText(catalogueTable)); });
    return tab;
}

QWidget* StudentPage::buildMyCoursesTab() {
    enrolledTable = makeTable({"Code", "Title", "Credits", "Teacher", ""});
    enrolledEmpty = makeMuted("You have not registered for any course yet. Use the "
                              "\"Register for courses\" tab.");
    QVBoxLayout* enrolledLayout = new QVBoxLayout;
    enrolledLayout->addWidget(enrolledTable);
    enrolledLayout->addWidget(enrolledEmpty);
    enrolledGroup = makeGroup("Registered this semester", enrolledLayout);

    waitlistTable = makeTable({"Code", "Title", "Your place in line", "Seats", ""});
    waitlistEmpty = makeMuted("You are not waiting for a seat in any course.");
    QVBoxLayout* waitLayout = new QVBoxLayout;
    waitLayout->addWidget(waitlistTable);
    waitLayout->addWidget(waitlistEmpty);
    waitLayout->addWidget(makeMuted("When a seat frees up, the first student in line who can "
                                    "take the course gets it automatically."));

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->addWidget(makeHint("Use the buttons on each row to drop a course or leave a "
                               "waitlist. Made a mistake? Press \"Undo my last change\" at "
                               "the top."));
    layout->addWidget(enrolledGroup);
    layout->addWidget(makeGroup("Waiting for a seat", waitLayout));
    layout->addStretch();
    return tab;
}

QWidget* StudentPage::buildTranscriptTab() {
    transcriptTable = makeTable({"Course", "Title", "Credits", "Grade", "Grade points", "Note"});
    transcriptSummary = makeMessage();

    QPushButton* saveButton = makeButton("Save transcript as a text file");
    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(transcriptSummary, 1);
    bottom->addWidget(saveButton, 0, Qt::AlignTop);

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 12, 0, 0);
    layout->addWidget(makeHint("Every graded course, oldest first. If you took a course again, "
                               "only the latest grade counts towards your CGPA."));
    layout->addWidget(transcriptTable, 1);
    layout->addLayout(bottom);

    connect(saveButton, &QPushButton::clicked, this, [this] { saveTranscript(); });
    return tab;
}

QWidget* StudentPage::buildPlannerTab() {
    // Left: can I take this course?
    courseBox = new QComboBox;
    fillCourseCombo(courseBox, university);
    treeView = makeTree({"Course", "Title", "Status"});
    checkMessage = makeMessage();

    QHBoxLayout* courseRow = new QHBoxLayout;
    courseRow->addWidget(new QLabel("Course:"));
    courseRow->addWidget(courseBox, 1);
    QVBoxLayout* treeLayout = new QVBoxLayout;
    treeLayout->addLayout(courseRow);
    treeLayout->addWidget(makeTreeLegend());
    treeLayout->addWidget(treeView, 1);
    treeLayout->addWidget(checkMessage);

    // Right: plan the remaining semesters.
    QPushButton* degreeButton = makeButton("Plan my whole degree", "primary");
    targetButton = makeButton("Plan up to this course");
    planView = makeTree({"Semester / course", "Title", "Credits"});
    planMessage = makeMessage();

    QHBoxLayout* planButtons = new QHBoxLayout;
    planButtons->addWidget(degreeButton);
    planButtons->addWidget(targetButton);
    planButtons->addStretch();
    QVBoxLayout* planLayout = new QVBoxLayout;
    planLayout->addWidget(makeMuted("At most 18 credits a semester, and every course after its "
                                    "prerequisites. Courses you are taking now count as "
                                    "passed."));
    planLayout->addLayout(planButtons);
    planLayout->addWidget(planView, 1);
    planLayout->addWidget(planMessage);

    QHBoxLayout* columns = new QHBoxLayout;
    columns->setSpacing(12);
    columns->addWidget(makeGroup("Can I take this course?", treeLayout), 1);
    columns->addWidget(makeGroup("Plan my remaining semesters", planLayout), 1);

    eligibleLabel = makeHint(QString());

    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->setContentsMargins(0, 4, 0, 0);
    layout->addLayout(columns, 1);
    layout->addWidget(eligibleLabel);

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
    int current = university.currentCredits(student);
    cgpaValue->setText(student.transcript.isEmpty() ? QString("-") : number(student.cgpa()));
    earnedValue->setText(QString::number(student.creditsEarned()));
    semesterValue->setText(QString("%1 credits").arg(current));
    waitingValue->setText(QString::number(student.waitlisted.size()));
    undoButton->setEnabled(!student.undoStack.isEmpty());

    fillCatalogue();
    fillMyCourses();
    fillTranscript();
    showTreeAndEligibility();

    SinglyLinkedList<std::string> open;
    planner.eligibleCourses(student, open);
    eligibleLabel->setText("<b>You can take these now</b> (all prerequisites passed): " +
                           (open.isEmpty() ? QString("none right now.") : joinList(open) + "."));
    if (planMode != 0) {
        showPlan();
    }
}

StudentPage::Status StudentPage::statusOf(const Course& course) const {
    Status status;
    if (student.hasPassed(course.code)) {
        status = {State::Passed, "Passed", Tone::Neutral};
    } else if (student.isEnrolled(course.code)) {
        status = {State::Registered, "Registered", Tone::Info};
    } else if (student.isWaitlisted(course.code)) {
        status = {State::Waitlisted,
                  QString("On waitlist, #%1").arg(registration.waitlistPosition(student, course)),
                  Tone::Info};
    } else {
        Eligibility eligibility;
        registration.checkEligibility(student, course, eligibility);
        if (!eligibility.missingPrerequisites.isEmpty()) {
            status = {State::NeedsPrerequisites,
                      "Needs " + joinList(eligibility.missingPrerequisites), Tone::Bad};
        } else if (eligibility.overCreditLimit) {
            status = {State::OverCredits, "Over 18 credits", Tone::Bad};
        } else if (course.isFull()) {
            status = {State::Full, "Full - join waitlist", Tone::Warn};
        } else {
            status = {State::Open, "You can register", Tone::Good};
        }
    }
    return status;
}

void StudentPage::fillCatalogue() {
    QString keep = selectedText(catalogueTable);
    {
        QSignalBlocker block(catalogueTable);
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
            Status status = statusOf(course);
            addRow(catalogueTable,
                   {qs(course.code), qs(course.title), QString::number(course.credits),
                    freeSeatsText(course), teacherName(university, course), status.text});
            setCellTone(catalogueTable->item(catalogueTable->rowCount() - 1, 5), status.tone);
        }
        fitColumns(catalogueTable);
        catalogueCount->setText(courses.size() == 1 ? QString("1 course")
                                                    : QString("%1 courses").arg(courses.size()));
        selectRowWithText(catalogueTable, keep);
    }
    showSelectedCourse();
}

void StudentPage::showSelectedCourse() {
    const Course* course = university.findCourse(ss(selectedText(catalogueTable)));
    if (course == nullptr) {
        detailTitle->setText("No course selected");
        detailInfo->setText("Click a course in the list to see its details and what you can do.");
        detailFacts->hide();
        detailMessage->hide();
        actionButton->hide();
        treeButton->hide();
        return;
    }
    detailFacts->show();
    detailMessage->show();
    actionButton->show();
    treeButton->show();

    detailTitle->setText(qs(course->code + "  " + course->title));
    detailInfo->setText(QString("%1 credits, taught by %2")
                            .arg(course->credits)
                            .arg(teacherName(university, *course)));
    int waiting = course->waitlist.size();
    detailFacts->setText(
        "<table>" +
        factRow("Seats", QString("%1 of %2 taken").arg(course->seatsTaken()).arg(course->capacity)) +
        factRow("Waitlist", waiting == 0 ? QString("nobody waiting")
                                         : QString("%1 waiting").arg(waiting)) +
        factRow("Prerequisites", prerequisitesText(university, *course)) + "</table>");

    Status status = statusOf(*course);
    Eligibility eligibility;
    registration.checkEligibility(student, *course, eligibility);
    const int limit = University::MAX_CREDITS_PER_SEMESTER;

    switch (status.state) {
        case State::Passed:
            setMessage(detailMessage, "You have already passed this course.", Tone::Good);
            actionButton->setText("Already passed");
            setButtonKind(actionButton, "primary");
            actionButton->setEnabled(false);
            break;
        case State::Registered:
            setMessage(detailMessage,
                       "You are registered for this course. If you drop it, your seat goes to "
                       "the next student in line.",
                       Tone::Info);
            actionButton->setText("Drop this course");
            setButtonKind(actionButton, "danger");
            actionButton->setEnabled(true);
            break;
        case State::Waitlisted:
            setMessage(detailMessage,
                       QString("You are number %1 in line. You get a seat automatically when "
                               "one frees up.")
                           .arg(registration.waitlistPosition(student, *course)),
                       Tone::Info);
            actionButton->setText("Leave the waitlist");
            setButtonKind(actionButton, "danger");
            actionButton->setEnabled(true);
            break;
        case State::NeedsPrerequisites: {
            CourseCheck check;
            std::string error;
            planner.checkCourse(student, course->code, check, error);
            setMessage(detailMessage, qs(check.message), Tone::Bad);
            actionButton->setText("Cannot register yet");
            setButtonKind(actionButton, "primary");
            actionButton->setEnabled(false);
            break;
        }
        case State::OverCredits:
            setMessage(detailMessage,
                       QString("This course would give you %1 credits this semester. The "
                               "limit is %2. Drop a course first.")
                           .arg(eligibility.creditsAfter)
                           .arg(limit),
                       Tone::Bad);
            actionButton->setText("Cannot register");
            setButtonKind(actionButton, "primary");
            actionButton->setEnabled(false);
            break;
        case State::Full:
            setMessage(detailMessage,
                       QString("All seats are taken. If you join the waitlist you will be "
                               "number %1 in line, and you get a seat automatically when one "
                               "frees up.")
                           .arg(waiting + 1),
                       Tone::Warn);
            actionButton->setText("Join the waitlist");
            setButtonKind(actionButton, "primary");
            actionButton->setEnabled(true);
            break;
        case State::Open:
            setMessage(detailMessage,
                       QString("You can register. You would then have %1 of %2 credits this "
                               "semester.")
                           .arg(eligibility.creditsAfter)
                           .arg(limit),
                       Tone::Good);
            actionButton->setText("Register for this course");
            setButtonKind(actionButton, "primary");
            actionButton->setEnabled(true);
            break;
    }
}

void StudentPage::fillMyCourses() {
    enrolledGroup->setTitle(QString("Registered this semester  (%1 of %2 credits)")
                                .arg(university.currentCredits(student))
                                .arg(University::MAX_CREDITS_PER_SEMESTER));

    clearRows(enrolledTable);
    for (auto* node = student.enrolled.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data);
        if (course == nullptr) continue;
        addRow(enrolledTable, {qs(course->code), qs(course->title),
                               QString::number(course->credits),
                               teacherName(university, *course), QString()});
        QString code = qs(course->code);
        addRowButton(enrolledTable, enrolledTable->rowCount() - 1, 4, "Drop", "danger",
                     [this, code] { drop(code); });
    }
    fitColumns(enrolledTable);
    fitHeightToRows(enrolledTable);
    enrolledTable->setVisible(enrolledTable->rowCount() > 0);
    enrolledEmpty->setVisible(enrolledTable->rowCount() == 0);

    clearRows(waitlistTable);
    for (auto* node = student.waitlisted.getHead(); node != nullptr; node = node->next) {
        const Course* course = university.findCourse(node->data);
        if (course == nullptr) continue;
        addRow(waitlistTable,
               {qs(course->code), qs(course->title),
                QString("%1 of %2")
                    .arg(registration.waitlistPosition(student, *course))
                    .arg(course->waitlist.size()),
                seatsText(*course), QString()});
        QString code = qs(course->code);
        addRowButton(waitlistTable, waitlistTable->rowCount() - 1, 4, "Leave waitlist", "danger",
                     [this, code] { leaveWaitlist(code); });
    }
    fitColumns(waitlistTable);
    fitHeightToRows(waitlistTable);
    waitlistTable->setVisible(waitlistTable->rowCount() > 0);
    waitlistEmpty->setVisible(waitlistTable->rowCount() == 0);
}

void StudentPage::fillTranscript() {
    clearRows(transcriptTable);
    for (auto* node = student.transcript.getHead(); node != nullptr; node = node->next) {
        const TranscriptEntry& entry = node->data;
        const Course* course = university.findCourse(entry.courseCode);
        bool replaced = student.latestAttempt(entry.courseCode) != &entry;
        bool passed = isPassingGrade(entry.grade);
        addRow(transcriptTable,
               {qs(entry.courseCode), course != nullptr ? qs(course->title) : QString(),
                QString::number(entry.credits), qs(entry.grade),
                number(gradePoints(entry.grade)),
                replaced ? QString("Replaced by a later attempt")
                         : passed ? QString() : QString("Failed, can be taken again")});
        QTableWidgetItem* gradeItem = transcriptTable->item(transcriptTable->rowCount() - 1, 3);
        setCellTone(gradeItem, replaced ? Tone::Neutral : passed ? Tone::Good : Tone::Bad);
    }
    fitColumns(transcriptTable);

    QString text = student.transcript.isEmpty()
                       ? QString("No graded courses yet.")
                       : QString("<b>CGPA %1</b>  from %2 credits earned.")
                             .arg(number(student.cgpa()))
                             .arg(student.creditsEarned());
    if (!student.enrolled.isEmpty()) {
        text += "  In progress this semester: " + joinList(student.enrolled) + ".";
    }
    setMessage(transcriptSummary, text, Tone::Info);
}

void StudentPage::showTreeAndEligibility() {
    QString code = comboCode(courseBox);
    if (code.isEmpty()) {
        return;
    }
    targetButton->setText("Plan up to " + code);

    SinglyLinkedList<TreeLine> lines;
    std::string error;
    if (!planner.prerequisiteTree(ss(code), &student, lines, error)) {
        setMessage(checkMessage, qs(error), Tone::Bad);
        return;
    }
    fillPrerequisiteTree(treeView, lines, university);

    CourseCheck check;
    if (planner.checkCourse(student, ss(code), check, error)) {
        setMessage(checkMessage, qs(check.message),
                   check.eligible() || check.alreadyPassed || check.takingNow ? Tone::Good
                                                                              : Tone::Bad);
    }
}

void StudentPage::showPlan() {
    SemesterPlan plan;
    std::string error;
    std::string target = planMode == 2 ? ss(planTarget) : std::string();
    planView->clear();
    if (!planner.planSemesters(student, plan, error, target)) {
        setMessage(planMessage, qs(error), Tone::Bad);
        return;
    }

    // One top-level item per semester, its courses underneath.
    auto* node = plan.courses.getHead();
    for (int semester = 1; semester <= plan.semesterCount; semester++) {
        QTreeWidgetItem* semesterItem = new QTreeWidgetItem(planView);
        semesterItem->setSizeHint(2, QSize(0, 28));   // last column: see fillPrerequisiteTree
        semesterItem->setText(0, QString("Semester %1").arg(semester));
        semesterItem->setText(2, QString("%1 credits").arg(plan.creditsInSemester(semester)));
        QFont bold = semesterItem->font(0);
        bold.setBold(true);
        semesterItem->setFont(0, bold);
        semesterItem->setFont(2, bold);
        semesterItem->setForeground(0, QBrush(QColor("#1E3A8A")));
        for (; node != nullptr && node->data.semester == semester; node = node->next) {
            const Course* course = university.findCourse(node->data.code);
            QTreeWidgetItem* item = new QTreeWidgetItem(semesterItem);
            item->setSizeHint(2, QSize(0, 26));
            item->setText(0, qs(node->data.code));
            item->setText(1, course != nullptr ? qs(course->title) : QString());
            item->setText(2, QString::number(node->data.credits));
        }
    }
    planView->expandAll();
    planView->resizeColumnToContents(0);
    planView->resizeColumnToContents(1);
    planView->setColumnWidth(0, planView->columnWidth(0) + 16);
    planView->setColumnWidth(1, planView->columnWidth(1) + 16);
    setMessage(planMessage, qs(plan.message), plan.complete ? Tone::Info : Tone::Warn);
}

// ---------------------------------------------------------------------------
// Actions
// ---------------------------------------------------------------------------

void StudentPage::courseAction() {
    QString code = selectedText(catalogueTable);
    const Course* course = university.findCourse(ss(code));
    if (course == nullptr) {
        return;
    }
    switch (statusOf(*course).state) {
        case State::Registered: drop(code); break;
        case State::Waitlisted: leaveWaitlist(code); break;
        case State::Full:
        case State::Open:       registerFor(code); break;
        default:                break;   // the button is disabled
    }
}

void StudentPage::registerFor(const QString& code) {
    ActionResult result = registration.registerCourse(student.regNo, ss(code));
    refresh();
    showResult(this, result);
}

void StudentPage::drop(const QString& code) {
    ActionResult result = registration.dropCourse(student.regNo, ss(code));
    refresh();
    showResult(this, result);
}

void StudentPage::leaveWaitlist(const QString& code) {
    ActionResult result = registration.leaveWaitlist(student.regNo, ss(code));
    refresh();
    showResult(this, result);
}

void StudentPage::showTreeOf(const QString& code) {
    int index = courseBox->findData(code);
    if (index >= 0) courseBox->setCurrentIndex(index);
    showTreeAndEligibility();
    tabs->setCurrentWidget(plannerTab);
}

void StudentPage::undo() {
    ActionResult result = registration.undoLastAction(student.regNo);
    refresh();
    showResult(this, result);
}

void StudentPage::saveTranscript() {
    std::string path;
    std::string error;
    if (!reports.exportTranscript(student, ss(exportFolder), path, error)) {
        showError(this, qs(error));
        return;
    }
    showInfo(this, "Transcript saved", "Saved to\n" + QDir::toNativeSeparators(qs(path)));
}
