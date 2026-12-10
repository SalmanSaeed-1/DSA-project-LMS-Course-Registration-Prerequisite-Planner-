#include "GuiUtil.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QFont>
#include <QFrame>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QSize>
#include <QStyle>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "core/Course.h"
#include "core/Planner.h"
#include "core/Registration.h"
#include "core/Reports.h"
#include "core/University.h"
#include "core/User.h"

namespace gui {

namespace {

// Text and background colour of each tone (the same as the style sheet).
QColor textColour(Tone tone) {
    switch (tone) {
        case Tone::Good:    return QColor("#15803D");
        case Tone::Bad:     return QColor("#B91C1C");
        case Tone::Warn:    return QColor("#B45309");
        case Tone::Info:    return QColor("#1D4ED8");
        case Tone::Neutral: break;
    }
    return QColor("#475569");
}

QColor backgroundColour(Tone tone) {
    switch (tone) {
        case Tone::Good:    return QColor("#DCFCE7");
        case Tone::Bad:     return QColor("#FEE2E2");
        case Tone::Warn:    return QColor("#FEF3C7");
        case Tone::Info:    return QColor("#DBEAFE");
        case Tone::Neutral: break;
    }
    return QColor("#F1F5F9");
}

const char* toneName(Tone tone) {
    switch (tone) {
        case Tone::Good:    return "good";
        case Tone::Bad:     return "bad";
        case Tone::Warn:    return "warn";
        case Tone::Info:    return "info";
        case Tone::Neutral: break;
    }
    return "none";
}

// Re-apply the style sheet after a property used by it has changed.
void repolish(QWidget* widget) {
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

}  // namespace

// ---------------------------------------------------------------------------
// Tables and trees
// ---------------------------------------------------------------------------

QTableWidget* makeTable(std::initializer_list<const char*> headers) {
    QTableWidget* table = new QTableWidget(0, static_cast<int>(headers.size()));
    int column = 0;
    for (const char* header : headers) {
        table->setHorizontalHeaderItem(column++, new QTableWidgetItem(header));
    }
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setWordWrap(false);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(34);
    table->horizontalHeader()->setStretchLastSection(true);
    table->horizontalHeader()->setHighlightSections(false);
    table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    return table;
}

QTreeWidget* makeTree(std::initializer_list<const char*> headers) {
    QTreeWidget* tree = new QTreeWidget;
    tree->setColumnCount(static_cast<int>(headers.size()));
    int column = 0;
    for (const char* header : headers) {
        tree->headerItem()->setText(column++, header);
    }
    tree->setAlternatingRowColors(true);
    tree->setSelectionMode(QAbstractItemView::NoSelection);
    tree->setFocusPolicy(Qt::NoFocus);
    return tree;
}

void clearRows(QTableWidget* table) {
    table->clearSelection();
    table->setRowCount(0);
}

void addRow(QTableWidget* table, std::initializer_list<QString> cells) {
    int row = table->rowCount();
    table->insertRow(row);
    int column = 0;
    for (const QString& cell : cells) {
        table->setItem(row, column++, new QTableWidgetItem(cell));
    }
}

QString selectedText(QTableWidget* table, int column) {
    int row = table->currentRow();
    if (row < 0) {
        return QString();
    }
    QTableWidgetItem* item = table->item(row, column);
    return (item == nullptr || !item->isSelected()) ? QString() : item->text();
}

void selectRowWithText(QTableWidget* table, const QString& text) {
    if (text.isEmpty()) {
        return;
    }
    for (int row = 0; row < table->rowCount(); row++) {
        QTableWidgetItem* item = table->item(row, 0);
        if (item != nullptr && item->text() == text) {
            table->selectRow(row);
            return;
        }
    }
}

void fitColumns(QTableWidget* table) {
    table->resizeColumnsToContents();
    // A little room after each column so the text does not touch the next.
    for (int column = 0; column + 1 < table->columnCount(); column++) {
        table->setColumnWidth(column, table->columnWidth(column) + 16);
    }
    table->horizontalHeader()->setStretchLastSection(true);
}

void fitHeightToRows(QTableWidget* table) {
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    int height = table->horizontalHeader()->sizeHint().height() + 2 * table->frameWidth();
    for (int row = 0; row < table->rowCount(); row++) {
        height += table->rowHeight(row);
    }
    table->setFixedHeight(height + 2);
}

void setCellTone(QTableWidgetItem* item, Tone tone) {
    item->setForeground(QBrush(textColour(tone)));
    item->setBackground(QBrush(backgroundColour(tone)));
    QFont bold = item->font();
    bold.setBold(true);
    item->setFont(bold);
}

// ---------------------------------------------------------------------------
// Buttons, labels and cards
// ---------------------------------------------------------------------------

QPushButton* makeButton(const QString& text, const char* kind, bool small) {
    QPushButton* button = new QPushButton(text);
    if (kind != nullptr) button->setProperty("kind", kind);
    if (small) button->setProperty("size", "small");
    button->setCursor(Qt::PointingHandCursor);
    button->setAutoDefault(false);
    return button;
}

void setButtonKind(QPushButton* button, const char* kind) {
    button->setProperty("kind", kind != nullptr ? kind : "");
    repolish(button);
}

QLabel* makeHint(const QString& text) {
    QLabel* label = new QLabel(text);
    label->setProperty("role", "hint");
    label->setWordWrap(true);
    return label;
}

QLabel* makeNote(const QString& text) {
    QLabel* label = new QLabel(text);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

QLabel* makeMuted(const QString& text) {
    QLabel* label = makeNote(text);
    label->setProperty("role", "muted");
    return label;
}

QLabel* makeTitle(const QString& text) {
    QLabel* label = new QLabel(text);
    label->setProperty("role", "title");
    label->setWordWrap(true);
    return label;
}

QLabel* makeMessage() {
    QLabel* label = makeNote();
    label->setProperty("tone", "none");
    return label;
}

void setMessage(QLabel* label, const QString& text, Tone tone) {
    label->setText(text);
    label->setProperty("tone", toneName(tone));
    repolish(label);
}

QGroupBox* makeGroup(const QString& title, QLayout* layout) {
    QGroupBox* group = new QGroupBox(title);
    group->setLayout(layout);
    return group;
}

QFrame* makeCard(QLayout* layout) {
    QFrame* card = new QFrame;
    card->setObjectName("card");
    card->setLayout(layout);
    return card;
}

QFrame* makeStat(const QString& caption, QLabel*& value) {
    QLabel* captionLabel = new QLabel(caption);
    captionLabel->setProperty("role", "statCaption");
    value = new QLabel;
    value->setProperty("role", "statValue");
    QVBoxLayout* layout = new QVBoxLayout;
    layout->setContentsMargins(14, 8, 14, 8);
    layout->setSpacing(0);
    layout->addWidget(captionLabel);
    layout->addWidget(value);
    return makeCard(layout);
}

QLabel* makeTreeLegend() {
    auto swatch = [](Tone tone, const char* text) {
        return QString("<span style='color:%1; font-size:13pt;'>&#9632;</span> %2")
            .arg(textColour(tone).name(), text);
    };
    QLabel* legend = new QLabel(swatch(Tone::Good, "passed") + "&nbsp;&nbsp;&nbsp;" +
                                swatch(Tone::Info, "taking now") + "&nbsp;&nbsp;&nbsp;" +
                                swatch(Tone::Bad, "not passed yet"));
    legend->setProperty("role", "muted");
    return legend;
}

// ---------------------------------------------------------------------------
// Courses
// ---------------------------------------------------------------------------

void fillCourseCombo(QComboBox* combo, const University& university) {
    QString keep = comboCode(combo);
    combo->clear();
    SinglyLinkedList<Course*> courses;
    university.catalogue().inOrder(courses);   // BST in-order: sorted by code
    for (auto* node = courses.getHead(); node != nullptr; node = node->next) {
        combo->addItem(qs(node->data->code + " - " + node->data->title), qs(node->data->code));
    }
    int index = combo->findData(keep);
    if (index >= 0) combo->setCurrentIndex(index);
}

QString comboCode(const QComboBox* combo) {
    return combo->currentIndex() < 0 ? QString() : combo->currentData().toString();
}

QString seatsText(const Course& course) {
    return QString("%1 / %2").arg(course.seatsTaken()).arg(course.capacity);
}

QString freeSeatsText(const Course& course) {
    if (!course.isFull()) {
        return QString("%1 of %2 free").arg(course.seatsFree()).arg(course.capacity);
    }
    int waiting = course.waitlist.size();
    return waiting == 0 ? QString("Full") : QString("Full, %1 waiting").arg(waiting);
}

QString prerequisitesText(const University& university, const Course& course) {
    const Graph& graph = university.prerequisites();
    QString text;
    for (auto* node = graph.prerequisitesOf(graph.indexOf(course.code)).getHead(); node;
         node = node->next) {
        if (!text.isEmpty()) text += ", ";
        text += qs(graph.codeOf(node->data));
    }
    return text.isEmpty() ? QString("None") : text;
}

QString teacherName(const University& university, const Course& course) {
    const User* teacher = university.findUser(course.teacher);
    return teacher != nullptr ? qs(teacher->name) : qs(course.teacher);
}

QString number(double value) { return qs(Reports::formatNumber(value)); }

void fillPrerequisiteTree(QTreeWidget* tree, const SinglyLinkedList<TreeLine>& lines,
                          const University& university) {
    tree->clear();
    const int count = lines.size();
    if (count == 0) {
        return;
    }
    // The lines come depth first, so the parent of a line at depth d is the
    // last line seen at depth d - 1.
    QTreeWidgetItem** lastAtDepth = new QTreeWidgetItem*[count];
    for (auto* node = lines.getHead(); node != nullptr; node = node->next) {
        const TreeLine& line = node->data;
        QTreeWidgetItem* item = line.depth == 0 ? new QTreeWidgetItem(tree)
                                                : new QTreeWidgetItem(lastAtDepth[line.depth - 1]);
        lastAtDepth[line.depth] = item;

        const Course* course = university.findCourse(line.code);
        // Taller rows. The hint goes on the last column: that one stretches,
        // so its width in the hint does not matter.
        item->setSizeHint(tree->columnCount() - 1, QSize(0, 28));
        item->setText(0, qs(line.code));
        item->setText(1, course != nullptr ? qs(course->title) : QString());
        item->setText(2, Planner::statusText(line.status));

        Tone tone = Tone::Neutral;
        switch (line.status) {
            case ChainStatus::Passed:     tone = Tone::Good; break;
            case ChainStatus::TakingNow:  tone = Tone::Info; break;
            case ChainStatus::NotPassed:  tone = Tone::Bad; break;
            case ChainStatus::NotChecked: break;
        }
        if (tone != Tone::Neutral) {
            QFont bold = item->font(0);
            bold.setBold(true);
            item->setFont(0, bold);
            item->setForeground(0, QBrush(textColour(tone)));
            item->setForeground(2, QBrush(textColour(tone)));
        }
    }
    delete[] lastAtDepth;
    tree->expandAll();
    for (int column = 0; column + 1 < tree->columnCount(); column++) {
        tree->resizeColumnToContents(column);
        tree->setColumnWidth(column, tree->columnWidth(column) + 16);
    }
}

// ---------------------------------------------------------------------------
// Messages
// ---------------------------------------------------------------------------

void showResult(QWidget* parent, const ActionResult& result) {
    if (result.ok()) {
        QMessageBox::information(parent, result.outcome == Outcome::Waitlisted ? "Waitlist" : "Done",
                                 qs(result.message));
    } else {
        QMessageBox::warning(parent, "Not done", qs(result.message));
    }
}

void showError(QWidget* parent, const QString& message) {
    QMessageBox::warning(parent, "Not done", message);
}

void showInfo(QWidget* parent, const QString& title, const QString& message) {
    QMessageBox::information(parent, title, message);
}

bool confirm(QWidget* parent, const QString& title, const QString& question) {
    return QMessageBox::question(parent, title, question, QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

}  // namespace gui
