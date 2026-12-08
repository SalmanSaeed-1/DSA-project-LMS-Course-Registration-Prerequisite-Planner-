#include <QApplication>
#include <QDir>
#include <QMessageBox>

#include <string>

#include "core/DataStore.h"
#include "core/University.h"
#include "gui/MainWindow.h"

// The data folder is looked for next to the program, one level up (when the
// program runs from build/), and in the current folder. If none exists, a
// "data" folder next to the program is used and created on the first save.
static QString findDataFolder() {
    QDir programDir(QCoreApplication::applicationDirPath());
    const QString candidates[] = {
        programDir.filePath("data"),
        programDir.filePath("../data"),
        QDir::current().filePath("data"),
    };
    for (const QString& path : candidates) {
        if (QDir(path).exists()) {
            return QDir(path).absolutePath();
        }
    }
    return programDir.filePath("data");
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("LMS Planner");

    University university;
    QString dataFolder = findDataFolder();
    std::string error;
    if (!DataStore::load(university, dataFolder.toStdString(), error)) {
        QMessageBox::critical(nullptr, "Could not load data",
                              "The data in " + dataFolder + " could not be loaded:\n\n" +
                                  QString::fromStdString(error));
    }

    MainWindow window(university, dataFolder);
    window.show();

    return app.exec();
}
