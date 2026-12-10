#ifndef GUI_UTIL_H
#define GUI_UTIL_H

// Small helpers shared by the screens: string conversion, read-only tables,
// buttons, hint boxes, cards, course pickers, the prerequisite tree widget
// and result messages. Qt only draws; every list shown comes from the
// project's own structures.

#include <QHBoxLayout>
#include <QObject>
#include <QPushButton>
#include <QString>
#include <QTableWidget>
#include <QWidget>

#include <initializer_list>
#include <string>

#include "ds/SinglyLinkedList.h"

class QComboBox;
class QFrame;
class QGroupBox;
class QLabel;
class QLayout;
class QTableWidgetItem;
class QTreeWidget;
class University;
struct ActionResult;
struct Course;
struct TreeLine;

namespace gui {

inline QString qs(const std::string& text) { return QString::fromStdString(text); }
inline std::string ss(const QString& text) { return text.trimmed().toStdString(); }

// How a message or a table cell should look: green, red, amber, blue or grey.
enum class Tone { Good, Bad, Warn, Info, Neutral };

// --- Tables and trees -------------------------------------------------------

// A read-only table that selects whole rows, one at a time.
QTableWidget* makeTable(std::initializer_list<const char*> headers);
// A tree view with these column headers.
QTreeWidget* makeTree(std::initializer_list<const char*> headers);
void clearRows(QTableWidget* table);
void addRow(QTableWidget* table, std::initializer_list<QString> cells);
// Text of a column in the selected row, or "" if no row is selected.
QString selectedText(QTableWidget* table, int column = 0);
// Select the row whose first column is this text (nothing if not found).
void selectRowWithText(QTableWidget* table, const QString& text);
// Size the columns to their contents (the last one stretches).
void fitColumns(QTableWidget* table);
// Make a short table exactly as tall as its rows, with no scroll bar.
void fitHeightToRows(QTableWidget* table);
// Colour one cell as a status badge.
void setCellTone(QTableWidgetItem* item, Tone tone);

// --- Buttons, labels and cards ----------------------------------------------

// kind: nullptr (normal), "primary" (main action) or "danger" (drop / delete).
QPushButton* makeButton(const QString& text, const char* kind = nullptr, bool small = false);
void setButtonKind(QPushButton* button, const char* kind);   // change it later
QLabel* makeHint(const QString& text);                  // blue "how to use" box
QLabel* makeNote(const QString& text = QString());     // word-wrapped label
QLabel* makeMuted(const QString& text = QString());    // grey, word-wrapped
QLabel* makeTitle(const QString& text = QString());    // large bold
// A message box inside the page: green, red, amber or blue background.
QLabel* makeMessage();
void setMessage(QLabel* label, const QString& text, Tone tone);

QGroupBox* makeGroup(const QString& title, QLayout* layout);
QFrame* makeCard(QLayout* layout);                      // white rounded panel
// A small card with a caption and a big value, e.g. "CGPA" / "3.54".
QFrame* makeStat(const QString& caption, QLabel*& value);
// Colour key for prerequisite trees: passed / taking now / not passed.
QLabel* makeTreeLegend();

// A small button inside a table cell, e.g. "Drop" on each row.
template <typename Callback>
void addRowButton(QTableWidget* table, int row, int column, const QString& text,
                  const char* kind, Callback onClick) {
    QWidget* holder = new QWidget;
    QHBoxLayout* layout = new QHBoxLayout(holder);
    layout->setContentsMargins(4, 2, 4, 2);
    QPushButton* button = makeButton(text, kind, true);
    layout->addWidget(button);
    layout->addStretch();
    QObject::connect(button, &QPushButton::clicked, table, onClick);
    table->setCellWidget(row, column, holder);
}

// --- Courses ----------------------------------------------------------------

// Every course as "CODE - Title" in catalogue order; the code is the item data.
void fillCourseCombo(QComboBox* combo, const University& university);
QString comboCode(const QComboBox* combo);

QString seatsText(const Course& course);                                // "3 / 40"
QString freeSeatsText(const Course& course);    // "37 of 40 free" or "Full, 2 waiting"
QString prerequisitesText(const University& university, const Course& course);
QString teacherName(const University& university, const Course& course);
QString number(double value);                                           // "3.52"

// Show a prerequisite tree (depth-first lines) as an indented tree widget,
// coloured by status when a student is given.
void fillPrerequisiteTree(QTreeWidget* tree, const SinglyLinkedList<TreeLine>& lines,
                          const University& university);

// --- Messages ---------------------------------------------------------------

// A message box: information when the action worked, a warning when not.
void showResult(QWidget* parent, const ActionResult& result);
void showError(QWidget* parent, const QString& message);
void showInfo(QWidget* parent, const QString& title, const QString& message);
// Yes / No question. True for Yes.
bool confirm(QWidget* parent, const QString& title, const QString& question);

}  // namespace gui

#endif // GUI_UTIL_H
