// Tests for the graph algorithms and the prerequisite planner: path and cycle
// search (DFS), curriculum order (DFS topological sort), impact of failing
// (BFS), prerequisite tree, eligibility and the semester planner (Kahn).

#include <filesystem>
#include <fstream>
#include <string>

#include "TestUtil.h"
#include "core/DataStore.h"
#include "core/Planner.h"
#include "core/Student.h"
#include "core/University.h"
#include "ds/Graph.h"

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

static std::string codesOf(const Graph& graph, const SinglyLinkedList<int>& list) {
    std::string out;
    for (auto* node = list.getHead(); node != nullptr; node = node->next) {
        if (!out.empty()) out += ",";
        out += graph.codeOf(node->data);
    }
    return out;
}

// Position of a value in a list (0-based), or -1.
template <typename T>
static int positionIn(const SinglyLinkedList<T>& list, const T& value) {
    int position = 0;
    for (auto* node = list.getHead(); node != nullptr; node = node->next, position++) {
        if (node->data == value) return position;
    }
    return -1;
}

// Every vertex once, and every prerequisite before the course that needs it.
static bool isValidOrder(const Graph& graph, const SinglyLinkedList<int>& order) {
    if (order.size() != graph.getVertexCount()) return false;
    for (int v = 0; v < graph.getVertexCount(); v++) {
        int at = positionIn(order, v);
        if (at == -1) return false;
        for (auto* node = graph.prerequisitesOf(v).getHead(); node; node = node->next) {
            if (positionIn(order, node->data) > at) return false;
        }
    }
    return true;
}

static bool loadSample(University& uni) {
    std::string error;
    if (!DataStore::load(uni, LMS_SAMPLE_DATA_DIR, error)) {
        std::cout << "  cannot load sample data: " << error << "\n";
        return false;
    }
    return true;
}

// A plan is valid when no semester goes over 18 credits, every course still
// to take appears exactly once, and each prerequisite is passed, being taken
// now, or planned in an earlier semester.
static bool planIsValid(const University& uni, const Student& student, const SemesterPlan& plan) {
    const Graph& graph = uni.prerequisites();
    for (int s = 1; s <= plan.semesterCount; s++) {
        if (plan.creditsInSemester(s) > University::MAX_CREDITS_PER_SEMESTER) return false;
    }
    for (int v = 0; v < uni.courseCount(); v++) {
        const std::string& code = uni.courseAt(v)->code;
        bool done = student.hasPassed(code) || student.isEnrolled(code);
        int semester = 0;
        int times = 0;
        for (auto* node = plan.courses.getHead(); node; node = node->next) {
            if (node->data.code == code) {
                semester = node->data.semester;
                times++;
            }
        }
        if (done ? times != 0 : times != 1) return false;
        if (done) continue;
        for (auto* p = graph.prerequisitesOf(v).getHead(); p; p = p->next) {
            const std::string& pre = graph.codeOf(p->data);
            if (student.hasPassed(pre) || student.isEnrolled(pre)) continue;
            bool earlier = false;
            for (auto* node = plan.courses.getHead(); node; node = node->next) {
                if (node->data.code == pre && node->data.semester < semester) earlier = true;
            }
            if (!earlier) return false;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Graph algorithms on a small graph
// ---------------------------------------------------------------------------

static void testGraphAlgorithms() {
    std::cout << "Graph algorithms (DFS, topological sort, BFS)\n";
    // Added in a scrambled order on purpose:
    //   CS102 needs CS101, CS201 needs CS102, AI201 needs CS102 and MT101.
    Graph graph;
    graph.addVertex("AI201");   // 0
    graph.addVertex("CS201");   // 1
    graph.addVertex("CS102");   // 2
    graph.addVertex("MT101");   // 3
    graph.addVertex("CS101");   // 4
    graph.addEdge("CS102", "CS101");
    graph.addEdge("CS201", "CS102");
    graph.addEdge("AI201", "CS102");
    graph.addEdge("AI201", "MT101");

    SinglyLinkedList<int> list;
    CHECK(graph.findPath(0, 4, list));                  // AI201 needs CS101 indirectly
    CHECK(codesOf(graph, list) == "AI201,CS102,CS101");
    CHECK(!graph.findPath(4, 0, list) && list.isEmpty());   // not the other way round
    CHECK(!graph.findPath(3, 4, list));                 // MT101 and CS101 are unrelated
    CHECK(!graph.findPath(0, 99, list));

    CHECK(!graph.findCycle(list) && list.isEmpty());

    // DFS topological sort: prerequisites first, every course once.
    CHECK(graph.topologicalSortDFS(list));
    CHECK(isValidOrder(graph, list));
    CHECK(codesOf(graph, list) == "MT101,CS101,CS102,AI201,CS201");

    // BFS: everything that needs CS101, nearest first.
    SinglyLinkedList<Graph::Reach> reached;
    graph.dependentsBFS(4, reached);
    std::string text;
    for (auto* node = reached.getHead(); node; node = node->next) {
        text += graph.codeOf(node->data.vertex) + ":" + std::to_string(node->data.depth) + " ";
    }
    CHECK(text == "CS102:1 CS201:2 AI201:2 ");
    graph.dependentsBFS(1, reached);
    CHECK(reached.isEmpty());                           // nothing needs CS201
    graph.dependentsBFS(-1, reached);
    CHECK(reached.isEmpty());

    // Graph::addEdge does not look for loops (University does), so a loop can
    // be made here to test the detection: CS101 now needs AI201.
    CHECK(graph.addEdge("CS101", "AI201"));
    CHECK(graph.findCycle(list));
    CHECK(codesOf(graph, list) == "AI201,CS102,CS101,AI201");
    CHECK(!graph.topologicalSortDFS(list) && list.isEmpty());
    CHECK(graph.findPath(4, 0, list));                  // still ends with a loop present
    CHECK(codesOf(graph, list) == "CS101,AI201");

    // A loop that does not start at vertex 0 and is reached from outside it.
    Graph other;
    other.addVertex("A1");
    other.addVertex("B1");
    other.addVertex("C1");
    other.addVertex("D1");
    other.addEdge("A1", "B1");
    other.addEdge("B1", "C1");
    other.addEdge("C1", "D1");
    other.addEdge("D1", "B1");
    CHECK(other.findCycle(list));
    CHECK(codesOf(other, list) == "B1,C1,D1,B1");
}

// ---------------------------------------------------------------------------
// University refuses loops
// ---------------------------------------------------------------------------

static void testLoopsRefused() {
    std::cout << "Prerequisite loops are refused\n";
    University uni;
    std::string e;
    uni.addFaculty("t", "Test Teacher", e);
    uni.addCourse("CS101", "Programming", 4, 30, "t", e);
    uni.addCourse("CS102", "OOP", 4, 30, "t", e);
    uni.addCourse("CS201", "Data Structures", 4, 30, "t", e);
    uni.addCourse("MT101", "Calculus", 3, 30, "t", e);
    CHECK(uni.addPrerequisite("CS102", "CS101", e));
    CHECK(uni.addPrerequisite("CS201", "CS102", e));

    std::string error;
    CHECK(!uni.addPrerequisite("CS101", "CS201", error));
    CHECK(error == "Cannot add CS201 as a prerequisite of CS101: it would create a loop "
                   "(CS101 needs CS201, which needs CS102, which needs CS101).");
    CHECK(!uni.addPrerequisite("cs101", "cs102", error));   // two-course loop
    CHECK(contains(error, "(CS101 needs CS102, which needs CS101)"));
    CHECK(uni.prerequisites().getEdgeCount() == 2);

    // Courses that are not on a path back are fine.
    CHECK(uni.addPrerequisite("CS201", "MT101", error));
    CHECK(uni.addPrerequisite("MT101", "CS101", error));
    CHECK(!uni.addPrerequisite("CS101", "MT101", error));
    CHECK(contains(error, "(CS101 needs MT101, which needs CS101)"));

    Planner planner(uni);
    SinglyLinkedList<std::string> cycle;
    CHECK(!planner.findCycle(cycle));

    // The sample data: a long loop through the whole chain.
    University sample;
    if (!loadSample(sample)) {
        CHECK(false);
        return;
    }
    CHECK(!sample.addPrerequisite("CS101", "AI402", error));
    CHECK(contains(error, "(CS101 needs AI402, which needs AI401, which needs AI301, which needs "
                          "AI202, which needs AI201, which needs CS102, which needs CS101)"));
    CHECK(sample.prerequisites().getEdgeCount() == 26);

    // A file with a loop is refused when loading.
    const std::string loopDir = std::string(LMS_TEST_OUTPUT_DIR) + "/loop";
    std::filesystem::remove_all(loopDir);
    std::filesystem::create_directories(loopDir);
    {
        std::ofstream users(loopDir + "/users.txt");
        users << "faculty|dr.x|Dr X|\n";
        std::ofstream courses(loopDir + "/courses.txt");
        courses << "CS101|Intro|4|40|dr.x\nCS102|OOP|4|40|dr.x\n";
        std::ofstream prerequisites(loopDir + "/prerequisites.txt");
        prerequisites << "CS102|CS101\nCS101|CS102\n";
    }
    University looped;
    CHECK(!DataStore::load(looped, loopDir, error));
    CHECK(contains(error, "prerequisites.txt line 2") && contains(error, "loop"));
}

// ---------------------------------------------------------------------------
// Prerequisite tree and eligibility
// ---------------------------------------------------------------------------

static void testPrerequisiteTree() {
    std::cout << "Prerequisite tree\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Planner planner(uni);
    Student* ali = uni.findStudent("2024101");   // passed semester 1, taking semester 2
    std::string error;

    SinglyLinkedList<TreeLine> tree;
    CHECK(planner.prerequisiteTree("ai202", ali, tree, error));
    std::string codes;
    std::string depths;
    std::string marks;
    for (auto* node = tree.getHead(); node; node = node->next) {
        codes += node->data.code + ",";
        depths += std::to_string(node->data.depth);
        marks += node->data.status == ChainStatus::Passed      ? "P"
                 : node->data.status == ChainStatus::TakingNow ? "T"
                                                               : "N";
    }
    // MT101 is needed along two routes, so it appears twice.
    CHECK(codes == "AI202,AI201,CS102,CS101,MT201,MT101,MT211,MT102,MT101,");
    CHECK(depths == "012312123");
    CHECK(marks == "NNTPNPNTP");

    std::string text = planner.formatTree(tree);
    CHECK(contains(text, "AI202 Machine Learning [not passed]\n"
                         "  AI201 Introduction to Artificial Intelligence [not passed]\n"
                         "    CS102 Object Oriented Programming [taking now]\n"
                         "      CS101 Introduction to Programming [passed]\n"));

    // Without a student nothing is marked.
    CHECK(planner.prerequisiteTree("CS214", nullptr, tree, error));
    CHECK(tree.size() == 4);   // CS214, CS102, CS101, MT111
    CHECK(tree.getHead()->data.status == ChainStatus::NotChecked);
    CHECK(planner.formatTree(tree) ==
          "CS214 Data Structures and Algorithms\n"
          "  CS102 Object Oriented Programming\n"
          "    CS101 Introduction to Programming\n"
          "  MT111 Discrete Mathematics");

    CHECK(planner.prerequisiteTree("CS101", ali, tree, error));
    CHECK(tree.size() == 1);
    CHECK(!planner.prerequisiteTree("XX999", ali, tree, error));
    CHECK(error == "No course with code XX999.");
}

static void testCheckCourse() {
    std::cout << "Eligibility check\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Planner planner(uni);
    std::string error;
    Student* ali = uni.findStudent("2024101");
    CourseCheck check;

    CHECK(planner.checkCourse(*ali, "AI202", check, error));
    CHECK(!check.eligible());
    CHECK(walkForward(check.missingPrerequisites.getHead()) == "AI201,MT201,MT211");
    CHECK(walkForward(check.stillNeeded.getHead()) == "CS102,AI201,MT201,MT102,MT211");
    CHECK(check.message == "You cannot take AI202 yet. Missing prerequisites: AI201, MT201, "
                           "MT211. Still needed first, in order: CS102 (taking now), AI201, "
                           "MT201, MT102 (taking now), MT211.");

    CHECK(planner.checkCourse(*ali, "MT201", check, error));
    CHECK(check.eligible());
    CHECK(check.message == "You can take MT201: all of its prerequisites are passed.");

    CHECK(planner.checkCourse(*ali, "CS101", check, error));
    CHECK(check.alreadyPassed && !check.eligible());
    CHECK(check.message == "You have already passed CS101.");

    CHECK(planner.checkCourse(*ali, "CS102", check, error));
    CHECK(check.takingNow && !check.eligible());
    CHECK(check.message == "You are taking CS102 this semester.");

    // Omar has passed everything AI202 needs (he is on its waitlist).
    CHECK(planner.checkCourse(*uni.findStudent("2022103"), "AI202", check, error));
    CHECK(check.eligible() && check.stillNeeded.isEmpty());

    // Fatima failed MT101 and is retaking it.
    CHECK(planner.checkCourse(*uni.findStudent("2024102"), "MT102", check, error));
    CHECK(!check.eligible());
    CHECK(walkForward(check.missingPrerequisites.getHead()) == "MT101");
    CHECK(contains(check.message, "MT101 (taking now)"));

    Student* fresh = uni.addStudent("2025001", "New Student", error);
    CHECK(planner.checkCourse(*fresh, "cs101", check, error));
    CHECK(check.message == "You can take CS101: it has no prerequisites.");
    CHECK(!planner.checkCourse(*fresh, "XX999", check, error));
}

static void testEligibleCourses() {
    std::cout << "Eligible courses\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Planner planner(uni);
    std::string error;
    SinglyLinkedList<std::string> list;

    planner.eligibleCourses(*uni.findStudent("2024101"), list);
    CHECK(walkForward(list.getHead()) == "MT201");
    planner.eligibleCourses(*uni.findStudent("2022103"), list);
    CHECK(walkForward(list.getHead()) == "AI202");
    planner.eligibleCourses(*uni.findStudent("2023101"), list);   // taking all she can
    CHECK(list.isEmpty());

    // A new student can take every course without prerequisites (sorted by code).
    Student* fresh = uni.addStudent("2025001", "New Student", error);
    planner.eligibleCourses(*fresh, list);
    CHECK(walkForward(list.getHead()) == "CS101,EE101,HM101,MT101,MT111,PH101");
}

// ---------------------------------------------------------------------------
// Semester planner
// ---------------------------------------------------------------------------

static void testSemesterPlanSample() {
    std::cout << "Semester planner (sample data)\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Planner planner(uni);
    std::string error;
    SemesterPlan plan;

    Student* ali = uni.findStudent("2024101");
    CHECK(planner.planSemesters(*ali, plan, error));
    CHECK(plan.complete);
    CHECK(planIsValid(uni, *ali, plan));
    CHECK(plan.semesterCount == 5 && plan.totalCredits == 49);
    CHECK(planner.formatPlan(plan) ==
          "Semester 1 (16 credits): CS214, MT201, MT211, AI201, CS221\n"
          "Semester 2 (12 credits): CS222, CS241, AI202, CS232\n"
          "Semester 3 (15 credits): CS331, AI301, AI302, AI303, AI304\n"
          "Semester 4 (3 credits): AI401\n"
          "Semester 5 (3 credits): AI402");
    CHECK(plan.message == "Semesters left to finish the degree: 5 semesters, 49 credits. This "
                          "assumes you pass the 5 courses you are taking now.");

    // Fatima failed MT101, so MT102 and everything after it moves back:
    // one semester more than Ali.
    Student* fatima = uni.findStudent("2024102");
    CHECK(planner.planSemesters(*fatima, plan, error));
    CHECK(planIsValid(uni, *fatima, plan));
    CHECK(plan.semesterCount == 6 && plan.totalCredits == 52);

    Student* omar = uni.findStudent("2022103");
    CHECK(planner.planSemesters(*omar, plan, error));
    CHECK(planIsValid(uni, *omar, plan));
    CHECK(planner.formatPlan(plan) ==
          "Semester 1 (6 credits): AI202, CS331\n"
          "Semester 2 (12 credits): AI301, AI302, AI303, AI304\n"
          "Semester 3 (3 credits): AI401\n"
          "Semester 4 (3 credits): AI402");

    // Every sample student gets a valid, complete plan.
    bool allValid = true;
    uni.students().forEach([&](const std::string&, Student* student) {
        SemesterPlan p;
        std::string err;
        if (!planner.planSemesters(*student, p, err) || !p.complete ||
            !planIsValid(uni, *student, p)) {
            allValid = false;
        }
    });
    CHECK(allValid);

    // Plan towards one course only.
    CHECK(planner.planSemesters(*ali, plan, error, "ai202"));
    CHECK(planner.formatPlan(plan) ==
          "Semester 1 (9 credits): MT201, MT211, AI201\n"
          "Semester 2 (3 credits): AI202");
    CHECK(contains(plan.message, "Semesters until AI202 is done: 2 semesters, 12 credits."));

    CHECK(planner.planSemesters(*ali, plan, error, "CS101"));
    CHECK(plan.complete && plan.semesterCount == 0);
    CHECK(plan.message == "You have already passed CS101.");
    CHECK(planner.planSemesters(*ali, plan, error, "CS102"));
    CHECK(plan.message == "You are taking CS102 this semester.");
    CHECK(!planner.planSemesters(*ali, plan, error, "XX999"));
    CHECK(error == "No course with code XX999.");
}

static void testSemesterPlanCredits() {
    std::cout << "Semester planner (credit limit)\n";
    // Four 6-credit courses and YY101, which needs XX601.
    University uni;
    std::string e;
    uni.addFaculty("t", "Test Teacher", e);
    uni.addCourse("XX601", "Big One", 6, 30, "t", e);
    uni.addCourse("XX602", "Big Two", 6, 30, "t", e);
    uni.addCourse("XX603", "Big Three", 6, 30, "t", e);
    uni.addCourse("XX604", "Big Four", 6, 30, "t", e);
    uni.addCourse("YY101", "Small", 3, 30, "t", e);
    uni.addPrerequisite("YY101", "XX601", e);
    Student* student = uni.addStudent("2025001", "New Student", e);

    Planner planner(uni);
    SemesterPlan plan;
    CHECK(planner.planSemesters(*student, plan, e));
    // 18 credits fill semester 1, so XX604 waits; YY101 can only follow XX601.
    CHECK(planner.formatPlan(plan) ==
          "Semester 1 (18 credits): XX601, XX602, XX603\n"
          "Semester 2 (9 credits): XX604, YY101");
    CHECK(plan.creditsInSemester(1) == 18 && plan.creditsInSemester(2) == 9);
    CHECK(plan.message == "Semesters left to finish the degree: 2 semesters, 27 credits.");
    CHECK(planIsValid(uni, *student, plan));

    // Nothing left once everything is passed.
    const char* codes[] = {"XX601", "XX602", "XX603", "XX604", "YY101"};
    for (const char* code : codes) {
        student->transcript.insertAtTail(TranscriptEntry{code, "A", uni.findCourse(code)->credits});
    }
    CHECK(planner.planSemesters(*student, plan, e));
    CHECK(plan.complete && plan.semesterCount == 0 && plan.courses.isEmpty());
    CHECK(plan.message == "Nothing left to plan: every course is passed or being taken now.");
}

// ---------------------------------------------------------------------------
// Admin reports
// ---------------------------------------------------------------------------

static void testAdminReports() {
    std::cout << "Cycle check, curriculum order and impact of failing\n";
    University uni;
    if (!loadSample(uni)) {
        CHECK(false);
        return;
    }
    Planner planner(uni);
    std::string error;

    SinglyLinkedList<std::string> list;
    CHECK(!planner.findCycle(list) && list.isEmpty());

    CHECK(planner.curriculumOrder(list));
    CHECK(list.size() == 25);
    SinglyLinkedList<int> order;
    CHECK(uni.prerequisites().topologicalSortDFS(order) && isValidOrder(uni.prerequisites(), order));
    // The sample catalogue already lists every course after its prerequisites,
    // so the DFS keeps that order.
    CHECK(walkForward(list.getHead()) ==
          "CS101,MT101,PH101,HM101,CS102,MT102,MT111,HM102,EE101,CS214,MT201,MT211,AI201,"
          "CS221,CS222,CS232,AI202,CS241,AI301,AI302,AI303,CS331,AI304,AI401,AI402");

    ImpactReport report;
    CHECK(planner.impactOfFailing("cs102", report, error));
    CHECK(report.delayed.size() == 13 && report.delayedCredits == 40);
    CHECK(report.message == "If a student fails CS102, 13 courses (40 credits) get delayed.");
    std::string codes;
    std::string steps;
    for (auto* node = report.delayed.getHead(); node; node = node->next) {
        codes += node->data.code + ",";
        steps += std::to_string(node->data.steps);
    }
    CHECK(codes == "CS214,AI201,CS222,CS232,CS241,AI202,CS331,AI304,AI301,AI302,AI303,AI401,AI402,");
    CHECK(steps == "1122223333345");

    CHECK(planner.impactOfFailing("CS101", report, error));
    CHECK(report.delayed.size() == 14 && report.delayedCredits == 44);
    CHECK(planner.impactOfFailing("AI401", report, error));
    CHECK(report.message == "If a student fails AI401, 1 course (3 credits) gets delayed.");
    CHECK(planner.impactOfFailing("AI402", report, error));
    CHECK(report.message == "Failing AI402 does not delay any other course.");
    CHECK(!planner.impactOfFailing("XX999", report, error));
}

void runPlannerTests() {
    testGraphAlgorithms();
    testLoopsRefused();
    testPrerequisiteTree();
    testCheckCourse();
    testEligibleCourses();
    testSemesterPlanSample();
    testSemesterPlanCredits();
    testAdminReports();
}
