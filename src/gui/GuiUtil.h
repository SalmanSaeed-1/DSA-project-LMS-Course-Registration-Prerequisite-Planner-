#ifndef GUI_UTIL_H
#define GUI_UTIL_H

// Small helpers shared by the screens: string conversion, read-only tables,
// course pickers, the prerequisite tree widget and result messages.
// Qt only draws; every list shown comes from the project's own structures.

#include <QString>

#include <initializer_list>
#include <string>

#include "ds/SinglyLinkedList.h"

class QComboBox;
class QGroupBox;
class QLabel;
class QLayout;
class QTableWidget;
class QTreeWidget;
class QWidget;
class University;
struct ActionResult;
struct Course;
struct TreeLine;

namespace gui {

inline QString qs(const std::string& text) { return QString::fromStdString(text); }
inline std::string ss(const QString& text) { return text.trimmed().toStdString(); }

// A read-only table that selects whole rows, one at a time.
QTableWidget* makeTable(std::initializer_list<const char*> headers);
// A tree view with these column headers.
QTreeWidget* makeTree(std::initializer_list<const char*> headers);
void clearRows(QTableWidget* table);
void addRow(QTableWidget* table, std::initializer_list<QString> cells);
// Text of a column in the selected row, or "" if no row is selected.
QString selectedText(QTableWidget* table, int column = 0);
// Size the columns to their contents (the last one stretches).
void fitColumns(QTableWidget* table);

QGroupBox* makeGroup(const QString& title, QLayout* layout);
QLabel* makeNote(const QString& text = QString());   // word-wrapped label

// Every course as "CODE - Title" in catalogue order; the code is the item data.
void fillCourseCombo(QComboBox* combo, const University& university);
QString comboCode(const QComboBox* combo);

QString seatsText(const Course& course);                                // "3 / 40"
QString prerequisitesText(const University& university, const Course& course);
QString number(double value);                                           // "3.52"

// Show a prerequisite tree (depth-first lines) as an indented tree widget,
// coloured by status when a student is given.
void fillPrerequisiteTree(QTreeWidget* tree, const SinglyLinkedList<TreeLine>& lines,
                          const University& university);

// A message box: information when the action worked, a warning when not.
void showResult(QWidget* parent, const ActionResult& result);
void showError(QWidget* parent, const QString& message);
// Yes / No question. True for Yes.
bool confirm(QWidget* parent, const QString& title, const QString& question);

}  // namespace gui

#endif // GUI_UTIL_H
