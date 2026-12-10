#include "Theme.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>
#include <QStyleFactory>

namespace gui {

namespace {

// Colours: blue #2563EB for actions, navy #1E3A8A for the top bar,
// grey-blue borders #D7DEE8 and a light page background #F4F6FA.
const char* const STYLE_SHEET = R"(
QMainWindow, QStackedWidget, QTabWidget > QWidget { background: #F4F6FA; }
QToolTip { background: #1F2937; color: white; border: none; padding: 4px 6px; }

/* Buttons */
QPushButton {
    background: white; color: #1F2937;
    border: 1px solid #C3CEDD; border-radius: 6px;
    padding: 6px 14px; min-height: 18px;
}
QPushButton:hover { background: #EEF3FB; border-color: #8FA6C8; }
QPushButton:pressed { background: #DCE6F5; }
QPushButton:disabled { color: #9AA8BA; background: #F1F4F8; border-color: #E1E7EF; }
QPushButton[kind="primary"] {
    background: #2563EB; color: white; border-color: #2563EB; font-weight: 600;
}
QPushButton[kind="primary"]:hover { background: #1D4ED8; border-color: #1D4ED8; }
QPushButton[kind="primary"]:pressed { background: #1E40AF; }
QPushButton[kind="primary"]:disabled { background: #AFC3EE; border-color: #AFC3EE; color: white; }
QPushButton[kind="danger"] { color: #B91C1C; border-color: #EBB4B4; font-weight: 600; }
QPushButton[kind="danger"]:hover { background: #FEE2E2; border-color: #DC2626; }
QPushButton[kind="danger"]:disabled { color: #9AA8BA; background: #F1F4F8; border-color: #E1E7EF; }
QPushButton[size="small"] { padding: 2px 10px; min-height: 16px; }
QPushButton[kind="segment"] { padding: 7px 0; color: #334155; font-weight: 600; }
QPushButton[kind="segment"]:checked { background: #2563EB; color: white; border-color: #2563EB; }

/* Inputs */
QLineEdit, QComboBox, QSpinBox {
    background: white; border: 1px solid #C3CEDD; border-radius: 6px;
    padding: 5px 8px; min-height: 18px; selection-background-color: #BFDBFE;
    selection-color: #0F172A;
}
QLineEdit:focus, QComboBox:focus, QSpinBox:focus { border: 1px solid #2563EB; }
QComboBox QAbstractItemView {
    background: white; border: 1px solid #C3CEDD;
    selection-background-color: #DBEAFE; selection-color: #0F172A;
}

/* Tabs */
QTabWidget::pane { border: none; }
QTabBar::tab {
    background: transparent; color: #475569; font-weight: 600;
    padding: 9px 18px; margin-right: 2px;
    border: none; border-bottom: 3px solid transparent;
}
QTabBar::tab:selected { color: #1D4ED8; border-bottom: 3px solid #2563EB; }
QTabBar::tab:hover:!selected { color: #0F172A; border-bottom: 3px solid #CBD5E1; }

/* Tables and trees */
QTableWidget, QTreeWidget, QListWidget {
    background: white; alternate-background-color: #F7F9FC;
    border: 1px solid #D7DEE8; border-radius: 6px;
    gridline-color: #EEF2F7; outline: 0;
    selection-background-color: #DBEAFE; selection-color: #0F172A;
}
QHeaderView::section {
    background: #F1F5F9; color: #334155; font-weight: 600;
    border: none; border-bottom: 1px solid #D7DEE8; padding: 6px 8px;
}

/* Cards (group boxes and frames named "card") */
QGroupBox {
    background: white; border: 1px solid #D7DEE8; border-radius: 8px;
    margin-top: 16px; padding: 14px 10px 10px 10px; font-weight: 600;
}
QGroupBox::title {
    subcontrol-origin: margin; left: 12px; padding: 0 4px; color: #1E3A8A;
}
QFrame#card { background: white; border: 1px solid #D7DEE8; border-radius: 8px; }
QFrame#card QLabel { background: transparent; }

/* Top bar */
QFrame#banner { background: #1E3A8A; }
QFrame#banner QLabel { color: white; background: transparent; }
QFrame#banner QLabel#roleChip {
    background: #3B5BBF; border-radius: 9px; padding: 2px 10px; font-weight: 600;
}
QFrame#banner QPushButton {
    background: transparent; color: white; border: 1px solid #8EA2DA;
}
QFrame#banner QPushButton:hover { background: #2B4AA6; }

/* Labels */
QLabel[role="title"] { font-size: 13pt; font-weight: 700; color: #0F172A; }
QLabel[role="muted"] { color: #64748B; }
QLabel[role="statValue"] { font-size: 16pt; font-weight: 700; color: #0F172A; }
QLabel[role="statCaption"] { color: #64748B; }
QLabel[role="hint"] {
    background: #EFF6FF; color: #1E3A8A;
    border: 1px solid #BFDBFE; border-radius: 6px; padding: 8px 10px;
}
QLabel[tone="good"] {
    background: #DCFCE7; color: #14532D; border: 1px solid #86EFAC;
    border-radius: 6px; padding: 8px 10px;
}
QLabel[tone="bad"] {
    background: #FEE2E2; color: #7F1D1D; border: 1px solid #FCA5A5;
    border-radius: 6px; padding: 8px 10px;
}
QLabel[tone="warn"] {
    background: #FEF3C7; color: #78350F; border: 1px solid #FCD34D;
    border-radius: 6px; padding: 8px 10px;
}
QLabel[tone="info"] {
    background: #DBEAFE; color: #1E3A8A; border: 1px solid #93C5FD;
    border-radius: 6px; padding: 8px 10px;
}
QLabel[tone="none"] { color: #64748B; padding: 8px 0; }

QStatusBar { background: #E9EEF5; color: #475569; }
QSplitter::handle { background: transparent; }
)";

}  // namespace

void applyTheme(QApplication& app) {
    app.setStyle(QStyleFactory::create("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor("#F4F6FA"));
    palette.setColor(QPalette::WindowText, QColor("#1F2937"));
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::AlternateBase, QColor("#F7F9FC"));
    palette.setColor(QPalette::Text, QColor("#1F2937"));
    palette.setColor(QPalette::Button, Qt::white);
    palette.setColor(QPalette::ButtonText, QColor("#1F2937"));
    palette.setColor(QPalette::Highlight, QColor("#DBEAFE"));
    palette.setColor(QPalette::HighlightedText, QColor("#0F172A"));
    palette.setColor(QPalette::PlaceholderText, QColor("#94A3B8"));
    palette.setColor(QPalette::ToolTipBase, QColor("#1F2937"));
    palette.setColor(QPalette::ToolTipText, Qt::white);
    app.setPalette(palette);

    QFont font("Segoe UI", 10);
    app.setFont(font);
    app.setStyleSheet(STYLE_SHEET);
}

}  // namespace gui
