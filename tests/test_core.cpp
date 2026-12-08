// Tests for the core model: grades, students, University and DataStore.

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "TestUtil.h"
#include "core/DataStore.h"
#include "core/Grades.h"
#include "core/Student.h"
#include "core/University.h"

#ifndef LMS_SAMPLE_DATA_DIR
#error "LMS_SAMPLE_DATA_DIR must be defined by CMake"
#endif
#ifndef LMS_TEST_OUTPUT_DIR
#error "LMS_TEST_OUTPUT_DIR must be defined by CMake"
#endif

static bool nearlyEqual(double a, double b) { return std::fabs(a - b) < 0.0001; }

// Whole file as a string, with '\r' removed so CRLF and LF files compare equal.
static std::string readFileText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream buffer;
    buffer << in.rdbuf();
    std::string text;
    for (char c : buffer.str()) {
        if (c != '\r') text += c;
    }
    return text;
}

static void testGrades() {
    std::cout << "Grades\n";
    CHECK(nearlyEqual(gradePoints("A"), 4.0));
    CHECK(nearlyEqual(gradePoints("B+"), 3.33));
    CHECK(nearlyEqual(gradePoints("F"), 0.0));
    CHECK(gradePoints("E") < 0);
    CHECK(isValidGrade("C-") && !isValidGrade("a") && !isValidGrade(""));
    CHECK(isPassingGrade("D") && !isPassingGrade("F") && !isPassingGrade("Z"));
}

static void testStudentRecord() {
    std::cout << "Student record\n";
    Student student;
    CHECK(nearlyEqual(student.cgpa(), 0.0));
    CHECK(student.latestAttempt("CS101") == nullptr);

    // Failed CS101, retook it for a B; MT101 got an A.
    student.transcript.insertAtTail(TranscriptEntry{"CS101", "F", 4});
    student.transcript.insertAtTail(TranscriptEntry{"MT101", "A", 3});
    student.transcript.insertAtTail(TranscriptEntry{"CS101", "B", 4});

    CHECK(student.latestAttempt("CS101")->grade == "B");
    CHECK(student.hasPassed("CS101"));
    CHECK(student.hasPassed("MT101"));
    CHECK(!student.hasPassed("CS102"));
    // Only the retake counts: (3.0 * 4 + 4.0 * 3) / 7
    CHECK(nearlyEqual(student.cgpa(), 24.0 / 7.0));
    CHECK(student.creditsEarned() == 7);

    // A failed latest attempt means not passed.
    Student failed;
    failed.transcript.insertAtTail(TranscriptEntry{"PH101", "F", 3});
    CHECK(!failed.hasPassed("PH101"));
    CHECK(failed.creditsEarned() == 0);
    CHECK(nearlyEqual(failed.cgpa(), 0.0));
}

static void testUniversityInput() {
    std::cout << "University input checks\n";
    University uni;
    std::string error;

    CHECK(uni.addFaculty("Dr.Sana", "Dr. Sana Tariq", error) != nullptr);
    CHECK(uni.findUser("dr.sana") != nullptr);   // username stored in lower case
    CHECK(uni.addFaculty("dr.sana", "Someone Else", error) == nullptr);
    CHECK(error.find("already taken") != std::string::npos);
    CHECK(uni.addAdmin("9admin", "Bad", error) == nullptr);       // must start with a letter
    CHECK(uni.addAdmin("admin", "Admin|Pipe", error) == nullptr);  // '|' not allowed
    CHECK(uni.addAdmin("admin", "Administrator", error) != nullptr);
    CHECK(uni.countUsers(Role::Faculty) == 1 && uni.countUsers(Role::Admin) == 1);

    CHECK(uni.addStudent("2024001", "Test Student", error) != nullptr);
    CHECK(uni.addStudent("2024001", "Copy", error) == nullptr);
    CHECK(uni.addStudent("20A4", "Letters", error) == nullptr);
    CHECK(uni.addStudent("2024002", "", error) == nullptr);
    CHECK(uni.findStudent(" 2024001 ") != nullptr);

    // Courses: code is upper-cased, teacher must be faculty.
    Course* cs101 = uni.addCourse("cs101", "Intro", 4, 30, "DR.SANA", error);
    CHECK(cs101 != nullptr && cs101->code == "CS101" && cs101->teacher == "dr.sana");
    CHECK(uni.findCourse("Cs101") == cs101);
    CHECK(uni.addCourse("CS101", "Again", 3, 30, "dr.sana", error) == nullptr);
    CHECK(uni.addCourse("101CS", "Bad code", 3, 30, "dr.sana", error) == nullptr);
    CHECK(uni.addCourse("CS102", "Bad credits", 0, 30, "dr.sana", error) == nullptr);
    CHECK(uni.addCourse("CS102", "Bad capacity", 3, 0, "dr.sana", error) == nullptr);
    CHECK(uni.addCourse("CS102", "Admin teaches", 3, 30, "admin", error) == nullptr);
    CHECK(uni.addCourse("CS102", "OOP", 3, 30, "dr.sana", error) != nullptr);
    CHECK(uni.courseCount() == 2);
    CHECK(walkForward(uni.findUser("dr.sana")->courses.getHead()) == "CS101,CS102");

    // Each course is also a graph vertex with the same index.
    const Graph& graph = uni.prerequisites();
    CHECK(graph.getVertexCount() == 2);
    CHECK(graph.indexOf("CS102") == 1 && uni.courseAt(1)->code == "CS102");

    CHECK(uni.addPrerequisite("cs102", "cs101", error));
    CHECK(!uni.addPrerequisite("CS102", "CS101", error));   // duplicate
    CHECK(!uni.addPrerequisite("CS101", "CS101", error));   // self
    CHECK(!uni.addPrerequisite("CS999", "CS101", error));   // unknown

    // currentCredits adds up the enrolled courses.
    Student* student = uni.findStudent("2024001");
    student->enrolled.insertAtTail("CS101");
    student->enrolled.insertAtTail("CS102");
    CHECK(uni.currentCredits(*student) == 7);

    uni.clear();
    CHECK(uni.courseCount() == 0 && uni.students().isEmpty() && uni.users().isEmpty());
    CHECK(uni.prerequisites().getVertexCount() == 0);
}

static void testSampleDataLoads() {
    std::cout << "Sample data loads\n";
    University uni;
    std::string error;
    bool loaded = DataStore::load(uni, LMS_SAMPLE_DATA_DIR, error);
    CHECK(loaded);
    if (!loaded) {
        std::cout << "    " << error << "\n";
        return;
    }

    CHECK(uni.courseCount() == 25);
    CHECK(uni.students().size() == 11);
    CHECK(uni.countUsers(Role::Faculty) == 5);
    CHECK(uni.countUsers(Role::Admin) == 1);
    CHECK(uni.prerequisites().getEdgeCount() == 26);

    // AI201 is full, with two students waiting.
    Course* ai201 = uni.findCourse("AI201");
    CHECK(ai201 != nullptr && ai201->isFull() && ai201->seatsFree() == 0);
    CHECK(ai201->waitlist.positionOf("2023104") == 1);
    CHECK(ai201->waitlist.positionOf("2023105") == 2);
    CHECK(uni.findStudent("2023105")->isWaitlisted("AI201"));

    // Fatima failed MT101 and is retaking it.
    Student* fatima = uni.findStudent("2024102");
    CHECK(fatima->name == "Fatima Noor");
    CHECK(!fatima->hasPassed("MT101") && fatima->isEnrolled("MT101"));
    CHECK(fatima->creditsEarned() == 10);
    CHECK(nearlyEqual(fatima->cgpa(), (3.0 * 4 + 2.33 * 3 + 3.33 * 3) / 13.0));
    CHECK(uni.currentCredits(*fatima) == 16);

    // Catalogue search by department.
    SinglyLinkedList<Course*> aiCourses;
    uni.catalogue().prefixSearch("AI", aiCourses);
    CHECK(aiCourses.size() == 8);
    CHECK(aiCourses.getHead()->data->code == "AI201");

    // Faculty course lists are rebuilt from courses.txt.
    CHECK(uni.findUser("dr.ayesha")->courses.size() == 6);
}

// The sample data must follow the same rules registration will enforce.
static void testSampleDataIsConsistent() {
    std::cout << "Sample data follows the registration rules\n";
    University uni;
    std::string error;
    if (!DataStore::load(uni, LMS_SAMPLE_DATA_DIR, error)) {
        CHECK(false);
        return;
    }
    const Graph& graph = uni.prerequisites();

    bool rulesHold = true;
    uni.students().forEach([&](const std::string&, Student* student) {
        if (uni.currentCredits(*student) > University::MAX_CREDITS_PER_SEMESTER) {
            std::cout << "    " << student->regNo << " has more than 18 credits\n";
            rulesHold = false;
        }
        for (auto* n = student->enrolled.getHead(); n != nullptr; n = n->next) {
            Course* course = uni.findCourse(n->data);
            if (student->hasPassed(course->code)) {
                std::cout << "    " << student->regNo << " already passed " << course->code << "\n";
                rulesHold = false;
            }
            int vertex = graph.indexOf(course->code);
            for (auto* p = graph.prerequisitesOf(vertex).getHead(); p; p = p->next) {
                if (!student->hasPassed(graph.codeOf(p->data))) {
                    std::cout << "    " << student->regNo << " is in " << course->code
                              << " without " << graph.codeOf(p->data) << "\n";
                    rulesHold = false;
                }
            }
        }
        for (auto* n = student->waitlisted.getHead(); n != nullptr; n = n->next) {
            if (!uni.findCourse(n->data)->isFull()) {
                std::cout << "    " << student->regNo << " waits for a course with free seats\n";
                rulesHold = false;
            }
        }
    });
    for (int i = 0; i < uni.courseCount(); i++) {
        if (uni.courseAt(i)->seatsTaken() > uni.courseAt(i)->capacity) {
            std::cout << "    " << uni.courseAt(i)->code << " is over capacity\n";
            rulesHold = false;
        }
    }
    CHECK(rulesHold);
}

static void testSaveAndReload() {
    std::cout << "Save and reload\n";
    const std::string outputDir = std::string(LMS_TEST_OUTPUT_DIR) + "/roundtrip";
    std::filesystem::remove_all(outputDir);

    University original;
    std::string error;
    CHECK(DataStore::load(original, LMS_SAMPLE_DATA_DIR, error));
    CHECK(DataStore::save(original, outputDir, error));

    // Saving the sample data reproduces the sample files exactly.
    const char* files[] = {"users.txt", "students.txt", "courses.txt", "prerequisites.txt",
                           "enrollments.txt", "waitlists.txt", "transcripts.txt"};
    for (const char* file : files) {
        bool same = readFileText(std::string(LMS_SAMPLE_DATA_DIR) + "/" + file) ==
                    readFileText(outputDir + "/" + file);
        if (!same) std::cout << "    " << file << " differs after saving\n";
        CHECK(same);
    }

    // The saved files load back to the same data.
    University reloaded;
    CHECK(DataStore::load(reloaded, outputDir, error));
    CHECK(reloaded.courseCount() == original.courseCount());
    CHECK(reloaded.students().size() == original.students().size());
    CHECK(reloaded.prerequisites().getEdgeCount() == original.prerequisites().getEdgeCount());
    CHECK(walkForward(reloaded.findCourse("CS214")->roster.getHead()) ==
          walkForward(original.findCourse("CS214")->roster.getHead()));
    CHECK(nearlyEqual(reloaded.findStudent("2022102")->cgpa(),
                      original.findStudent("2022102")->cgpa()));

    // Loading an empty folder gives an empty university.
    University empty;
    CHECK(DataStore::load(empty, outputDir + "/does-not-exist", error));
    CHECK(empty.courseCount() == 0 && empty.students().isEmpty());
}

static void testLoadErrors() {
    std::cout << "Load errors\n";
    const std::string badDir = std::string(LMS_TEST_OUTPUT_DIR) + "/bad";
    std::filesystem::remove_all(badDir);
    std::filesystem::create_directories(badDir);
    {
        std::ofstream users(badDir + "/users.txt");
        users << "# comment\n\nfaculty|dr.x|Dr X\n";
        std::ofstream courses(badDir + "/courses.txt");
        courses << "# comment\nCS101|Intro|4|40|dr.x\nCS102|OOP|four|40|dr.x\n";
    }

    University uni;
    std::string error;
    CHECK(!DataStore::load(uni, badDir, error));
    CHECK(error.find("courses.txt line 3") != std::string::npos);
    CHECK(error.find("not a number") != std::string::npos);
    CHECK(uni.courseCount() == 0 && uni.users().isEmpty());   // nothing half-loaded

    {
        std::ofstream courses(badDir + "/courses.txt");
        courses << "CS101|Intro|4|40\n";   // missing teacher field
    }
    CHECK(!DataStore::load(uni, badDir, error));
    CHECK(error.find("expected 5 fields") != std::string::npos);
}

void runCoreTests() {
    testGrades();
    testStudentRecord();
    testUniversityInput();
    testSampleDataLoads();
    testSampleDataIsConsistent();
    testSaveAndReload();
    testLoadErrors();
}
