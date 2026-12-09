// Tests for sorting, reports (merit list, most demanded courses, full
// sections, class lists, transcripts), grade entry and admin record changes.

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "TestUtil.h"
#include "core/Course.h"
#include "core/DataStore.h"
#include "core/Registration.h"
#include "core/Reports.h"
#include "core/Student.h"
#include "core/University.h"
#include "core/User.h"
#include "ds/Sorting.h"

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

static std::string joinInts(const int values[], int n) {
    std::string out;
    for (int i = 0; i < n; i++) {
        if (i > 0) out += ",";
        out += std::to_string(values[i]);
    }
    return out;
}

static std::string regNosOf(const SinglyLinkedList<const Student*>& list) {
    std::string out;
    for (auto* node = list.getHead(); node != nullptr; node = node->next) {
        if (!out.empty()) out += ",";
        out += node->data->regNo;
    }
    return out;
}

static bool loadSample(University& uni) {
    std::string error;
    if (!DataStore::load(uni, LMS_SAMPLE_DATA_DIR, error)) {
        std::cout << "  cannot load sample data: " << error << "\n";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Sorting algorithms
// ---------------------------------------------------------------------------

struct Item {
    int key;
    char label;
};

template <typename SortFunction>
static std::string stableResult(SortFunction sortItems) {
    Item items[] = {{2, 'a'}, {1, 'b'}, {2, 'c'}, {1, 'd'}, {0, 'e'}};
    sortItems(items, 5);
    std::string labels;
    for (const Item& item : items) labels += item.label;
    return labels;
}

static void testSorting() {
    std::cout << "Sorting (merge, insertion, bubble)\n";
    auto ascending = [](int a, int b) { return a < b; };
    auto descending = [](int a, int b) { return a > b; };

    // The examples from the class files.
    int merge1[] = {12, 11, 13, 5, 6};
    mergeSort(merge1, 5, ascending);
    CHECK(joinInts(merge1, 5) == "5,6,11,12,13");
    int merge2[] = {38, 27, 43, 3, 9, 82, 10};
    mergeSort(merge2, 7, ascending);
    CHECK(joinInts(merge2, 7) == "3,9,10,27,38,43,82");
    int insertion[] = {9, 5, 1, 4, 3};
    insertionSort(insertion, 5, ascending);
    CHECK(joinInts(insertion, 5) == "1,3,4,5,9");
    int bubble[] = {4, 3, 2, 1};
    bubbleSort(bubble, 4, ascending);
    CHECK(joinInts(bubble, 4) == "1,2,3,4");

    // Any order, given by the comparison.
    int numbers[] = {3, 1, 2};
    mergeSort(numbers, 3, descending);
    CHECK(joinInts(numbers, 3) == "3,2,1");
    insertionSort(numbers, 3, ascending);
    CHECK(joinInts(numbers, 3) == "1,2,3");
    bubbleSort(numbers, 3, descending);
    CHECK(joinInts(numbers, 3) == "3,2,1");

    // Empty and single-item arrays.
    int one[] = {7};
    mergeSort(one, 0, ascending);
    insertionSort(one, 0, ascending);
    bubbleSort(one, 1, ascending);
    CHECK(one[0] == 7);

    // All three are stable: equal keys keep their order (b before d, a before c).
    auto byKey = [](const Item& x, const Item& y) { return x.key < y.key; };
    CHECK(stableResult([&](Item* a, int n) { mergeSort(a, n, byKey); }) == "ebdac");
    CHECK(stableResult([&](Item* a, int n) { insertionSort(a, n, byKey); }) == "ebdac");
    CHECK(stableResult([&](Item* a, int n) { bubbleSort(a, n, byKey); }) == "ebdac");

    // A large array (the class version used stack arrays inside merge).
    const int n = 5000;
    int* big = new int[n];
    for (int i = 0; i < n; i++) big[i] = (i * 7919) % n;   // a mix of 0..n-1
    mergeSort(big, n, ascending);
    bool sorted = true;
    for (int i = 0; i < n; i++) {
        if (big[i] != i) sorted = false;
    }
    CHECK(sorted);
    delete[] big;
}

// ---------------------------------------------------------------------------
// Reports
// ---------------------------------------------------------------------------

static void testMeritList() {
    std::cout << "Merit list\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Reports reports(uni);
    SinglyLinkedList<MeritEntry> merit;
    reports.meritList(merit);
    CHECK(merit.size() == 11);

    std::string order;
    std::string ranks;
    for (auto* node = merit.getHead(); node != nullptr; node = node->next) {
        if (!order.empty()) order += ",";
        order += node->data.student->regNo;
        ranks += std::to_string(node->data.rank) + " ";
    }
    CHECK(order == "2022102,2023101,2023105,2024103,2024101,2022101,2023103,2023102,2022103,"
                   "2024102,2023104");
    CHECK(ranks == "1 2 3 4 5 6 7 8 9 10 11 ");
    CHECK(merit.getHead()->data.student->name == "Sara Malik");
    CHECK(Reports::formatNumber(merit.getHead()->data.cgpa) == "3.91");
    CHECK(merit.getHead()->data.creditsEarned == 45);
    CHECK(Reports::formatNumber(merit.getTail()->data.cgpa) == "1.71");

    // Ties: same CGPA shares a rank; more credits first, then registration number.
    University small;
    std::string e;
    small.addFaculty("t", "Teacher", e);
    Student* a = small.addStudent("1003", "Four Credits", e);
    Student* b = small.addStudent("1002", "Three Credits", e);
    Student* c = small.addStudent("1001", "Also Three", e);
    Student* d = small.addStudent("1004", "Lower", e);
    small.addStudent("1005", "No Grades", e);
    a->transcript.insertAtTail(TranscriptEntry{"CS101", "A", 4});
    b->transcript.insertAtTail(TranscriptEntry{"MT101", "A", 3});
    c->transcript.insertAtTail(TranscriptEntry{"HM101", "A", 3});
    d->transcript.insertAtTail(TranscriptEntry{"PH101", "B", 3});

    Reports smallReports(small);
    smallReports.meritList(merit);
    order.clear();
    ranks.clear();
    for (auto* node = merit.getHead(); node != nullptr; node = node->next) {
        order += node->data.student->regNo + " ";
        ranks += std::to_string(node->data.rank) + " ";
    }
    CHECK(order == "1003 1001 1002 1004 ");   // 1005 has no grades, so no rank
    CHECK(ranks == "1 1 1 4 ");
}

static void testCourseReports() {
    std::cout << "Most demanded courses and full sections\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Reports reports(uni);
    SinglyLinkedList<CourseDemand> list;

    reports.mostDemanded(list);
    CHECK(list.size() == 25);
    std::string top;
    int shown = 0;
    for (auto* node = list.getHead(); node != nullptr && shown < 7; node = node->next, shown++) {
        top += node->data.course->code + ":" + std::to_string(node->data.registered) + "+" +
               std::to_string(node->data.waiting) + " ";
    }
    // Equal demand keeps catalogue (code) order: AI201, CS214, MT211 all have 5.
    CHECK(top == "MT201:6+0 AI201:3+2 CS214:5+0 MT211:5+0 EE101:4+0 AI202:2+1 CS102:3+0 ");
    CHECK(list.getTail()->data.course->code == "PH101" && list.getTail()->data.demand() == 0);

    reports.fullSections(list);
    CHECK(list.size() == 2);
    CHECK(list.getHead()->data.course->code == "AI201" && list.getHead()->data.waiting == 2);
    CHECK(list.getTail()->data.course->code == "AI202" && list.getTail()->data.waiting == 1);

    // Two more seats in AI202: Omar moves in from the waitlist and one seat
    // stays free, so it is no longer full.
    Registration registration(uni);
    CHECK(registration.changeCapacity("AI202", 4).ok());
    reports.fullSections(list);
    CHECK(list.size() == 1 && list.getHead()->data.course->code == "AI201");
}

static void testClassLists() {
    std::cout << "Class lists\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Reports reports(uni);
    std::string error;
    SinglyLinkedList<const Student*> list;

    CHECK(reports.classList("mt201", ClassListOrder::RegistrationOrder, list, error));
    CHECK(regNosOf(list) == "2023101,2023102,2023103,2023104,2023105,2024103");
    CHECK(reports.classList("MT201", ClassListOrder::LatestFirst, list, error));
    CHECK(regNosOf(list) == "2024103,2023105,2023104,2023103,2023102,2023101");
    // Ayesha, Bilal, Hamza, Maryam, Usman, Zainab.
    CHECK(reports.classList("MT201", ClassListOrder::Alphabetical, list, error));
    CHECK(regNosOf(list) == "2023103,2023104,2024103,2023105,2023102,2023101");
    CHECK(list.getHead()->data->name == "Ayesha Siddiqui");

    CHECK(reports.classList("AI301", ClassListOrder::Alphabetical, list, error));
    CHECK(list.isEmpty());
    CHECK(!reports.classList("XX999", ClassListOrder::RegistrationOrder, list, error));
    CHECK(error == "No course with code XX999.");

    // Names are compared ignoring case; equal names go by registration number.
    University small;
    std::string e;
    small.addFaculty("t", "Teacher", e);
    Course* course = small.addCourse("CS101", "Programming", 4, 30, "t", e);
    small.addStudent("3003", "sara khan", e);
    small.addStudent("3001", "Zara", e);
    small.addStudent("3002", "Sara Khan", e);
    small.addStudent("3004", "ahmed", e);
    Registration registration(small);
    const char* order[] = {"3003", "3001", "3002", "3004"};
    for (const char* regNo : order) registration.registerCourse(regNo, "CS101");
    CHECK(course->seatsTaken() == 4);
    Reports smallReports(small);
    CHECK(smallReports.classList("CS101", ClassListOrder::Alphabetical, list, e));
    CHECK(regNosOf(list) == "3004,3002,3003,3001");
}

static void testTranscript() {
    std::cout << "Transcript text and export\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Reports reports(uni);
    const Student* fatima = uni.findStudent("2024102");
    std::string text = reports.transcriptText(*fatima);
    CHECK(contains(text, "Transcript of Fatima Noor (2024102)\n\n"));
    CHECK(contains(text, "MT101   Calculus I"));
    CHECK(contains(text, "\nCredits earned: 10\nCGPA: 2.23\n"));
    CHECK(contains(text, "In progress: MT101, CS102, MT111, HM102, EE101\n"));
    CHECK(!contains(text, "replaced"));

    std::string error;
    Student* fresh = uni.addStudent("2025001", "New Student", error);
    text = reports.transcriptText(*fresh);
    CHECK(contains(text, "No graded courses yet.") && contains(text, "CGPA: 0.00"));
    CHECK(!contains(text, "In progress"));

    const std::string folder = std::string(LMS_TEST_OUTPUT_DIR) + "/exports";
    std::filesystem::remove_all(folder);
    std::string path;
    CHECK(reports.exportTranscript(*fatima, folder, path, error));
    CHECK(path == folder + "/transcript_2024102.txt");
    std::ifstream in(path);
    std::stringstream saved;
    saved << in.rdbuf();
    CHECK(saved.str() == reports.transcriptText(*fatima));
}

// ---------------------------------------------------------------------------
// Grade entry
// ---------------------------------------------------------------------------

static void testGradeEntry() {
    std::cout << "Grade entry\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Registration registration(uni);
    Reports reports(uni);
    Student* ali = uni.findStudent("2024101");
    Course* cs102 = uni.findCourse("CS102");

    // Refused: not the teacher, not faculty, bad grade, not on the class list.
    ActionResult result = registration.enterGrade("dr.ayesha", "CS102", "2024101", "A");
    CHECK(!result.ok() && result.message == "You do not teach CS102.");
    result = registration.enterGrade("admin", "CS102", "2024101", "A");
    CHECK(!result.ok() && result.message == "Only faculty members can enter grades.");
    result = registration.enterGrade("dr.bilal", "CS102", "2024101", "Z");
    CHECK(!result.ok() && contains(result.message, "not a valid grade"));
    result = registration.enterGrade("dr.bilal", "CS102", "2022101", "A");
    CHECK(!result.ok() && contains(result.message, "is not on the class list of CS102"));
    CHECK(ali->isEnrolled("CS102") && cs102->seatsTaken() == 3);

    // The course moves from current courses to the transcript.
    result = registration.enterGrade("Dr.Bilal", "cs102", "2024101", " b+ ");
    CHECK(result.ok());
    CHECK(result.message == "Grade B+ entered for Ali Raza (2024101) in CS102.");
    CHECK(!ali->isEnrolled("CS102") && ali->hasPassed("CS102"));
    CHECK(ali->transcript.getTail()->data.courseCode == "CS102");
    CHECK(ali->transcript.getTail()->data.grade == "B+");
    CHECK(ali->transcript.getTail()->data.credits == 4);
    CHECK(cs102->seatsTaken() == 2 && !cs102->roster.contains("2024101"));
    CHECK(uni.currentCredits(*ali) == 12);
    CHECK(!registration.enterGrade("dr.bilal", "CS102", "2024101", "A").ok());   // only once

    // A retake replaces the old grade in the CGPA.
    Student* fatima = uni.findStudent("2024102");
    result = registration.enterGrade("dr.usman", "MT101", "2024102", "B");
    CHECK(result.ok() && fatima->hasPassed("MT101"));
    CHECK(fatima->creditsEarned() == 13);
    CHECK(Reports::formatNumber(fatima->cgpa()) == "2.92");   // (12 + 9 + 6.99 + 9.99) / 13
    std::string text = reports.transcriptText(*fatima);
    CHECK(contains(text, "F      0.00  (replaced by a later attempt)"));

    result = registration.enterGrade("dr.sana", "EE101", "2023104", "F");
    CHECK(result.ok() && contains(result.message, "failed and can be taken again"));
    CHECK(!uni.findStudent("2023104")->hasPassed("EE101"));

    // Grading does not move waitlisted students into the course.
    Course* ai202 = uni.findCourse("AI202");
    CHECK(registration.enterGrade("dr.ayesha", "AI202", "2022101", "A-").ok());
    CHECK(ai202->seatsTaken() == 1 && ai202->waitlist.size() == 1);

    // The new grades are saved and loaded back.
    const std::string folder = std::string(LMS_TEST_OUTPUT_DIR) + "/graded";
    std::string error;
    CHECK(DataStore::save(uni, folder, error));
    University reloaded;
    CHECK(DataStore::load(reloaded, folder, error));
    const Student* aliAgain = reloaded.findStudent("2024101");
    CHECK(aliAgain != nullptr && aliAgain->hasPassed("CS102") && !aliAgain->isEnrolled("CS102"));
    CHECK(Reports::formatNumber(reloaded.findStudent("2024102")->cgpa()) == "2.92");
}

// ---------------------------------------------------------------------------
// Admin: deleting students and faculty
// ---------------------------------------------------------------------------

static void testDeleteStudent() {
    std::cout << "Delete student\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Registration registration(uni);
    std::string error;

    // Still on class lists: University will not delete the record directly.
    CHECK(!uni.removeStudent("2023101", error) && contains(error, "still registered"));

    // Zainab leaves AI201 (full), so Bilal moves in from its waitlist.
    ActionResult result = registration.deleteStudent("2023101");
    CHECK(result.ok());
    CHECK(contains(result.message, "Deleted student Zainab Ahmed (2023101)."));
    CHECK(contains(result.message, "Bilal Khan (2023104) was moved from the waitlist into AI201."));
    CHECK(uni.findStudent("2023101") == nullptr);
    CHECK(!uni.findCourse("CS214")->roster.contains("2023101"));
    CHECK(uni.findCourse("AI201")->roster.contains("2023104"));
    CHECK(uni.findCourse("AI201")->waitlist.size() == 1);

    // Maryam is waiting for AI201: she is taken off the waitlist too.
    CHECK(registration.deleteStudent("2023105").ok());
    CHECK(uni.findCourse("AI201")->waitlist.isEmpty());
    CHECK(!uni.findCourse("MT201")->roster.contains("2023105"));

    CHECK(!registration.deleteStudent("2023101").ok());   // already gone

    // The data saved afterwards loads cleanly (no class list points at them).
    const std::string folder = std::string(LMS_TEST_OUTPUT_DIR) + "/deleted";
    CHECK(DataStore::save(uni, folder, error));
    University reloaded;
    CHECK(DataStore::load(reloaded, folder, error));
    CHECK(reloaded.students().size() == 9);
}

static void testFacultyChanges() {
    std::cout << "Delete faculty and change teacher\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    std::string error;

    CHECK(!uni.removeFaculty("dr.ayesha", error));
    CHECK(error == "Dr. Ayesha Malik still teaches CS214, AI201, AI202, CS241, AI301, AI304. "
                   "Give these courses to another teacher first.");
    CHECK(!uni.removeFaculty("admin", error) && contains(error, "is not a faculty member"));
    CHECK(!uni.removeFaculty("nobody", error));

    CHECK(!uni.setTeacher("CS214", "admin", error));
    CHECK(!uni.setTeacher("XX999", "dr.bilal", error));

    CHECK(uni.addFaculty("dr.nadia", "Dr. Nadia Karim", error) != nullptr);
    const char* courses[] = {"CS214", "AI201", "AI202", "CS241", "AI301", "AI304"};
    for (const char* code : courses) {
        CHECK(uni.setTeacher(code, "Dr.Nadia", error));
    }
    CHECK(uni.findCourse("CS214")->teacher == "dr.nadia");
    CHECK(uni.findUser("dr.nadia")->courses.size() == 6);
    CHECK(uni.findUser("dr.ayesha")->courses.isEmpty());

    CHECK(uni.removeFaculty("dr.ayesha", error));
    CHECK(uni.findUser("dr.ayesha") == nullptr);
    CHECK(uni.countUsers(Role::Faculty) == 5);

    // The new teacher can grade the course; the old one no longer exists.
    Registration registration(uni);
    CHECK(registration.enterGrade("dr.nadia", "CS214", "2023102", "A").ok());
    CHECK(!registration.enterGrade("dr.ayesha", "CS214", "2023103", "A").ok());

    const std::string folder = std::string(LMS_TEST_OUTPUT_DIR) + "/faculty";
    CHECK(DataStore::save(uni, folder, error));
    University reloaded;
    CHECK(DataStore::load(reloaded, folder, error));
    CHECK(reloaded.findCourse("AI304")->teacher == "dr.nadia");
}

void runReportsTests() {
    testSorting();
    testMeritList();
    testCourseReports();
    testClassLists();
    testTranscript();
    testGradeEntry();
    testDeleteStudent();
    testFacultyChanges();
}
