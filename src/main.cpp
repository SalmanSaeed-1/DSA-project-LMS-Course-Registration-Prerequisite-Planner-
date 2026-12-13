#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>

#include <string>

#include "core/DataStore.h"
#include "core/University.h"
#include "gui/MainWindow.h"
#include "gui/Theme.h"

// The program works on its own copy of the data, in a "data" folder next to
// the program. The first time it runs, the sample data from the project's
// data/ folder is copied there. This keeps the sample files (which the tests
// check) unchanged; delete the copy to start again from the sample data.
static QString prepareDataFolder() {
    QDir programDir(QCoreApplication::applicationDirPath());
    QString working = programDir.filePath("data");
    if (QDir(working).exists()) {
        return QDir(working).absolutePath();
    }

    QDir().mkpath(working);
#ifdef LMS_SAMPLE_DATA_DIR
    QDir sample(QStringLiteral(LMS_SAMPLE_DATA_DIR));
    if (sample.exists()) {
        const char* const files[] = {"users.txt",       "students.txt",    "courses.txt",
                                     "prerequisites.txt", "enrollments.txt", "waitlists.txt",
                                     "transcripts.txt"};
        for (const char* name : files) {
            QFile::copy(sample.filePath(name), QDir(working).filePath(name));
        }
    }
#endif
    return QDir(working).absolutePath();
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("LMS Planner");
    gui::applyTheme(app);

    University university;
    QString dataFolder = prepareDataFolder();
    std::string error;
    if (!DataStore::load(university, dataFolder.toStdString(), error)) {
        // Do not continue: saving later would overwrite the files with
        // whatever was loaded before the error.
        QMessageBox::critical(nullptr, "Could not load data",
                              "The data in " + dataFolder + " could not be loaded:\n\n" +
                                  QString::fromStdString(error) +
                                  "\n\nFix the file (or delete the folder to start again "
                                  "from the sample data) and run the program again.");
        return 1;
    }

    // Without any admin account nobody could manage the system. This one
    // logs in as admin / admin123 (the same as the sample admin).
    if (university.countUsers(Role::Admin) == 0 &&
        university.addAdmin("admin", "Administrator", error) != nullptr) {
        university.setUserPassword("admin", "admin123", error);
    }

    MainWindow window(university, dataFolder);
    window.showMaximized();   // the tables need the room
    return app.exec();
}
