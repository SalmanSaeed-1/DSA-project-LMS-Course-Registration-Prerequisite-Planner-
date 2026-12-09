#include "GuiUtil.h"

#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLayout>
#include <QMessageBox>
#include <QTableWidget>
#include <QTreeWidget>

#include "core/Course.h"
#include "core/Planner.h"
#include "core/Registration.h"
#include "core/Reports.h"
#include "core/University.h"

namespace gui {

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
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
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

void fitColumns(QTableWidget* table) {
    table->resizeColumnsToContents();
    table->horizontalHeader()->setStretchLastSection(true);
}

QGroupBox* makeGroup(const QString& title, QLayout* layout) {
    QGroupBox* group = new QGroupBox(title);
    group->setLayout(layout);
    return group;
}

QLabel* makeNote(const QString& text) {
    QLabel* label = new QLabel(text);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    return label;
}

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

QString prerequisitesText(const University& university, const Course& course) {
    const Graph& graph = university.prerequisites();
    QString text;
    for (auto* node = graph.prerequisitesOf(graph.indexOf(course.code)).getHead(); node;
         node = node->next) {
        if (!text.isEmpty()) text += ", ";
        text += qs(graph.codeOf(node->data));
    }
    return text.isEmpty() ? QString("-") : text;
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
        item->setText(0, qs(line.code));
        item->setText(1, course != nullptr ? qs(course->title) : QString());
        item->setText(2, Planner::statusText(line.status));

        QColor colour;
        switch (line.status) {
            case ChainStatus::Passed:     colour = QColor(46, 125, 50); break;    // green
            case ChainStatus::TakingNow:  colour = QColor(21, 101, 192); break;   // blue
            case ChainStatus::NotPassed:  colour = QColor(198, 40, 40); break;    // red
            case ChainStatus::NotChecked: break;
        }
        if (colour.isValid()) {
            item->setForeground(0, QBrush(colour));
            item->setForeground(2, QBrush(colour));
        }
    }
    delete[] lastAtDepth;
    tree->expandAll();
    tree->resizeColumnToContents(0);
    tree->resizeColumnToContents(1);
}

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

bool confirm(QWidget* parent, const QString& title, const QString& question) {
    return QMessageBox::question(parent, title, question, QMessageBox::Yes | QMessageBox::No,
                                 QMessageBox::No) == QMessageBox::Yes;
}

}  // namespace gui
