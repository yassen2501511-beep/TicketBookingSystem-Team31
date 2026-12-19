#include <QApplication>
#include "MainWindow.h"

// Colours: dark navy background, lighter navy panels,
// blue = main buttons, teal = secondary buttons/highlights, muted red = cancel buttons.
const char* STYLE = R"(
    QMainWindow, QDialog, QMessageBox { background-color: #0f1b33; }
    QWidget { color: #e6edf7; font-size: 13px; }

    QTabWidget::pane { background-color: #16264a; border: 1px solid #2a3b5f; }
    QTabBar::tab { background-color: #16264a; color: #c5d0e6; padding: 8px 12px;
                   border: 1px solid #2a3b5f; }
    QTabBar::tab:selected { background-color: #0d9488; color: white; }
    QTabBar::tab:hover:!selected { background-color: #1d3160; }

    QLineEdit, QComboBox { background-color: #0f1b33; border: 1px solid #2a3b5f;
                           border-radius: 4px; padding: 5px; }
    QLineEdit:focus, QComboBox:focus { border: 1px solid #14b8a6; }
    QComboBox QAbstractItemView { background-color: #16264a;
                                  selection-background-color: #0d9488; }

    QPushButton { background-color: #1f6feb; color: white; border: none;
                  border-radius: 4px; padding: 8px 16px; font-weight: bold; }
    QPushButton:hover { background-color: #3b82f6; }
    QPushButton#tealButton { background-color: #0d9488; }
    QPushButton#tealButton:hover { background-color: #14b8a6; }
    QPushButton#redButton { background-color: #b84a4a; }
    QPushButton#redButton:hover { background-color: #cf5c5c; }

    QTableWidget { background-color: #16264a; alternate-background-color: #1a2d57;
                   gridline-color: #2a3b5f; border: 1px solid #2a3b5f;
                   selection-background-color: #0d9488; selection-color: white; }
    QHeaderView::section { background-color: #0b1428; color: white; padding: 6px;
                           border: none; font-weight: bold; }
)";

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");      // same look on every operating system
    app.setStyleSheet(STYLE);    // apply the colours to the whole program

    MainWindow window;
    window.show();
    return app.exec();
}
