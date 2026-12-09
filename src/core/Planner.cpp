#include "core/Planner.h"

#include "core/Course.h"
#include "core/Student.h"
#include "core/University.h"
#include "ds/CircularQueue.h"
#include "ds/Graph.h"

namespace {

// "CS102, MT111"
std::string joinCodes(const SinglyLinkedList<std::string>& codes) {
    std::string text;
    for (auto* node = codes.getHead(); node != nullptr; node = node->next) {
        if (!text.empty()) text += ", ";
        text += node->data;
    }
    return text;
}

// "1 course", "13 courses"
std::string countOf(int count, const std::string& word) {
    return std::to_string(count) + " " + word + (count == 1 ? "" : "s");
}

}  // namespace

int SemesterPlan::creditsInSemester(int semester) const {
    int total = 0;
    for (auto* node = courses.getHead(); node != nullptr; node = node->next) {
        if (node->data.semester == semester) {
            total += node->data.credits;
        }
    }
    return total;
}

Planner::Planner(const University& university) : university(university) {}

const char* Planner::statusText(ChainStatus status) {
    switch (status) {
        case ChainStatus::Passed:     return "passed";
        case ChainStatus::TakingNow:  return "taking now";
        case ChainStatus::NotPassed:  return "not passed";
        case ChainStatus::NotChecked: return "";
    }
    return "";
}

ChainStatus Planner::statusOf(const Student* student, const std::string& code) const {
    if (student == nullptr) return ChainStatus::NotChecked;
    if (student->hasPassed(code)) return ChainStatus::Passed;
    if (student->isEnrolled(code)) return ChainStatus::TakingNow;
    return ChainStatus::NotPassed;
}

// ---------------------------------------------------------------------------
// Prerequisite tree (recursive DFS)
// ---------------------------------------------------------------------------

void Planner::addTreeLines(int vertex, int depth, const Student* student,
                           SinglyLinkedList<TreeLine>& out) const {
    const Graph& graph = university.prerequisites();
    const std::string& code = graph.codeOf(vertex);
    out.insertAtTail(TreeLine{code, depth, statusOf(student, code)});

    // University refuses loops, so this always ends; the depth check is only
    // a guard against endless recursion.
    if (depth > graph.getVertexCount()) {
        return;
    }
    for (auto* node = graph.prerequisitesOf(vertex).getHead(); node; node = node->next) {
        addTreeLines(node->data, depth + 1, student, out);
    }
}

bool Planner::prerequisiteTree(const std::string& courseCode, const Student* student,
                               SinglyLinkedList<TreeLine>& out, std::string& error) const {
    out.clear();
    std::string code = University::normalizeCode(courseCode);
    int vertex = university.prerequisites().indexOf(code);
    if (vertex == -1) {
        error = "No course with code " + code + ".";
        return false;
    }
    addTreeLines(vertex, 0, student, out);
    return true;
}

std::string Planner::formatTree(const SinglyLinkedList<TreeLine>& tree) const {
    std::string text;
    for (auto* node = tree.getHead(); node != nullptr; node = node->next) {
        const TreeLine& line = node->data;
        if (!text.empty()) text += "\n";
        text += std::string(line.depth * 2, ' ') + line.code;
        Course* course = university.findCourse(line.code);
        if (course != nullptr) {
            text += " " + course->title;
        }
        if (line.status != ChainStatus::NotChecked) {
            text += std::string(" [") + statusText(line.status) + "]";
        }
    }
    return text;
}

// ---------------------------------------------------------------------------
// Eligibility
// ---------------------------------------------------------------------------

// Post-order DFS: a course is added after the courses it needs, so the list
// comes out in an order the courses can be taken. Passed courses are not
// added and their own prerequisites are not visited.
void Planner::collectNeeded(int vertex, const Student& student, bool* seen,
                            SinglyLinkedList<std::string>& out) const {
    const Graph& graph = university.prerequisites();
    for (auto* node = graph.prerequisitesOf(vertex).getHead(); node; node = node->next) {
        int prerequisite = node->data;
        if (seen[prerequisite]) {
            continue;
        }
        seen[prerequisite] = true;
        const std::string& code = graph.codeOf(prerequisite);
        if (student.hasPassed(code)) {
            continue;
        }
        collectNeeded(prerequisite, student, seen, out);
        out.insertAtTail(code);
    }
}

bool Planner::checkCourse(const Student& student, const std::string& courseCode,
                          CourseCheck& out, std::string& error) const {
    out.missingPrerequisites.clear();
    out.stillNeeded.clear();
    out.message.clear();

    Course* course = university.findCourse(courseCode);
    if (course == nullptr) {
        error = "No course with code " + University::normalizeCode(courseCode) + ".";
        return false;
    }
    const Graph& graph = university.prerequisites();
    int vertex = graph.indexOf(course->code);

    out.alreadyPassed = student.hasPassed(course->code);
    out.takingNow = student.isEnrolled(course->code);

    for (auto* node = graph.prerequisitesOf(vertex).getHead(); node; node = node->next) {
        const std::string& code = graph.codeOf(node->data);
        if (!student.hasPassed(code)) {
            out.missingPrerequisites.insertAtTail(code);
        }
    }

    bool* seen = new bool[graph.getVertexCount()]();
    seen[vertex] = true;
    collectNeeded(vertex, student, seen, out.stillNeeded);
    delete[] seen;

    if (out.alreadyPassed) {
        out.message = "You have already passed " + course->code + ".";
    } else if (out.takingNow) {
        out.message = "You are taking " + course->code + " this semester.";
    } else if (out.missingPrerequisites.isEmpty()) {
        out.message = "You can take " + course->code + ": " +
                      (graph.prerequisitesOf(vertex).isEmpty()
                           ? "it has no prerequisites."
                           : "all of its prerequisites are passed.");
    } else {
        // Mark the courses of the chain that the student is taking right now.
        std::string needed;
        for (auto* node = out.stillNeeded.getHead(); node; node = node->next) {
            if (!needed.empty()) needed += ", ";
            needed += node->data;
            if (student.isEnrolled(node->data)) needed += " (taking now)";
        }
        out.message = "You cannot take " + course->code + " yet. Missing prerequisites: " +
                      joinCodes(out.missingPrerequisites) +
                      ". Still needed first, in order: " + needed + ".";
    }
    return true;
}

void Planner::eligibleCourses(const Student& student, SinglyLinkedList<std::string>& out) const {
    out.clear();
    const Graph& graph = university.prerequisites();
    SinglyLinkedList<Course*> catalogue;
    university.catalogue().inOrder(catalogue);   // BST in-order = sorted by code

    for (auto* node = catalogue.getHead(); node != nullptr; node = node->next) {
        const Course* course = node->data;
        if (student.hasPassed(course->code) || student.isEnrolled(course->code)) {
            continue;
        }
        bool allPassed = true;
        int vertex = graph.indexOf(course->code);
        for (auto* p = graph.prerequisitesOf(vertex).getHead(); p && allPassed; p = p->next) {
            allPassed = student.hasPassed(graph.codeOf(p->data));
        }
        if (allPassed) {
            out.insertAtTail(course->code);
        }
    }
}

// ---------------------------------------------------------------------------
// Semester planner (Kahn's algorithm)
// ---------------------------------------------------------------------------

// DFS from the target down its prerequisites, marking every course that still
// has to be taken. Passed courses and courses being taken now stop the walk.
void Planner::markNeeded(int vertex, const Student& student, bool* needed) const {
    const Graph& graph = university.prerequisites();
    needed[vertex] = true;
    for (auto* node = graph.prerequisitesOf(vertex).getHead(); node; node = node->next) {
        int prerequisite = node->data;
        const std::string& code = graph.codeOf(prerequisite);
        if (!needed[prerequisite] && !student.hasPassed(code) && !student.isEnrolled(code)) {
            markNeeded(prerequisite, student, needed);
        }
    }
}

bool Planner::planSemesters(const Student& student, SemesterPlan& out, std::string& error,
                            const std::string& targetCourse) const {
    out.courses.clear();
    out.semesterCount = 0;
    out.totalCredits = 0;
    out.complete = false;
    out.message.clear();

    const Graph& graph = university.prerequisites();
    const int n = university.courseCount();   // course i is graph vertex i
    std::string target = University::normalizeCode(targetCourse);

    // 1. Which courses still have to be taken.
    bool* needed = new bool[n]();
    if (target.empty()) {
        for (int v = 0; v < n; v++) {
            const std::string& code = university.courseAt(v)->code;
            needed[v] = !student.hasPassed(code) && !student.isEnrolled(code);
        }
    } else {
        int vertex = graph.indexOf(target);
        if (vertex == -1) {
            delete[] needed;
            error = "No course with code " + target + ".";
            return false;
        }
        if (student.hasPassed(target) || student.isEnrolled(target)) {
            delete[] needed;
            out.complete = true;
            out.message = student.hasPassed(target)
                              ? "You have already passed " + target + "."
                              : "You are taking " + target + " this semester.";
            return true;
        }
        markNeeded(vertex, student, needed);
    }

    // 2. Kahn's algorithm: for each needed course, count the needed
    //    prerequisites it is still waiting for (its in-degree).
    int* waiting = new int[n]();
    int neededCount = 0;
    for (int v = 0; v < n; v++) {
        if (!needed[v]) continue;
        neededCount++;
        for (auto* node = graph.prerequisitesOf(v).getHead(); node; node = node->next) {
            if (needed[node->data]) waiting[v]++;
        }
    }

    CircularQueue<int> ready;   // courses that can be taken this semester
    CircularQueue<int> later;   // courses for next semester
    for (int v = 0; v < n; v++) {
        if (needed[v] && waiting[v] == 0) ready.enqueue(v);
    }

    // 3. One semester at a time: take ready courses while they fit in 18
    //    credits. Courses that do not fit wait for the next semester, ahead
    //    of the courses this semester unlocks (a prerequisite has to be
    //    passed before the course that needs it, so never the same semester).
    int placed = 0;
    while (!ready.isEmpty()) {
        int semester = out.semesterCount + 1;
        int credits = 0;
        SinglyLinkedList<int> taken;

        int v;
        while (ready.dequeue(v)) {
            const Course* course = university.courseAt(v);
            if (credits + course->credits <= University::MAX_CREDITS_PER_SEMESTER) {
                taken.insertAtTail(v);
                credits += course->credits;
                out.courses.insertAtTail(PlannedCourse{semester, course->code, course->credits});
            } else {
                later.enqueue(v);
            }
        }
        if (taken.isEmpty()) {
            break;   // cannot happen: no course has more than 6 credits
        }
        out.semesterCount = semester;
        out.totalCredits += credits;

        for (auto* node = taken.getHead(); node != nullptr; node = node->next) {
            placed++;
            for (auto* d = graph.dependentsOf(node->data).getHead(); d; d = d->next) {
                if (needed[d->data] && --waiting[d->data] == 0) {
                    later.enqueue(d->data);
                }
            }
        }
        while (later.dequeue(v)) {
            ready.enqueue(v);
        }
    }
    delete[] needed;
    delete[] waiting;

    // 4. Summary.
    out.complete = (placed == neededCount);
    if (!out.complete) {
        out.message = "Some courses could not be planned because their prerequisites form a loop.";
        return true;
    }
    if (neededCount == 0) {
        out.message = "Nothing left to plan: every course is passed or being taken now.";
        return true;
    }
    std::string summary = countOf(out.semesterCount, "semester") + ", " +
                          countOf(out.totalCredits, "credit") + ".";
    out.message = target.empty() ? "Semesters left to finish the degree: " + summary
                                 : "Semesters until " + target + " is done: " + summary;
    if (!student.enrolled.isEmpty()) {
        out.message += " This assumes you pass the " + countOf(student.enrolled.size(), "course") +
                       " you are taking now.";
    }
    return true;
}

std::string Planner::formatPlan(const SemesterPlan& plan) const {
    std::string text;
    auto* node = plan.courses.getHead();
    for (int semester = 1; semester <= plan.semesterCount; semester++) {
        std::string codes;
        int credits = 0;
        for (; node != nullptr && node->data.semester == semester; node = node->next) {
            if (!codes.empty()) codes += ", ";
            codes += node->data.code;
            credits += node->data.credits;
        }
        if (!text.empty()) text += "\n";
        text += "Semester " + std::to_string(semester) + " (" + std::to_string(credits) +
                " credits): " + codes;
    }
    return text;
}

// ---------------------------------------------------------------------------
// Admin reports
// ---------------------------------------------------------------------------

bool Planner::findCycle(SinglyLinkedList<std::string>& cycle) const {
    cycle.clear();
    const Graph& graph = university.prerequisites();
    SinglyLinkedList<int> vertices;
    if (!graph.findCycle(vertices)) {
        return false;
    }
    for (auto* node = vertices.getHead(); node != nullptr; node = node->next) {
        cycle.insertAtTail(graph.codeOf(node->data));
    }
    return true;
}

bool Planner::curriculumOrder(SinglyLinkedList<std::string>& order) const {
    order.clear();
    const Graph& graph = university.prerequisites();
    SinglyLinkedList<int> vertices;
    if (!graph.topologicalSortDFS(vertices)) {
        return false;
    }
    for (auto* node = vertices.getHead(); node != nullptr; node = node->next) {
        order.insertAtTail(graph.codeOf(node->data));
    }
    return true;
}

bool Planner::impactOfFailing(const std::string& courseCode, ImpactReport& out,
                              std::string& error) const {
    out.delayed.clear();
    out.delayedCredits = 0;
    out.message.clear();

    const Graph& graph = university.prerequisites();
    out.course = University::normalizeCode(courseCode);
    int vertex = graph.indexOf(out.course);
    if (vertex == -1) {
        error = "No course with code " + out.course + ".";
        return false;
    }

    SinglyLinkedList<Graph::Reach> reached;
    graph.dependentsBFS(vertex, reached);
    for (auto* node = reached.getHead(); node != nullptr; node = node->next) {
        out.delayed.insertAtTail(DelayedCourse{graph.codeOf(node->data.vertex), node->data.depth});
        out.delayedCredits += university.courseAt(node->data.vertex)->credits;
    }

    int count = out.delayed.size();
    if (count == 0) {
        out.message = "Failing " + out.course + " does not delay any other course.";
    } else {
        out.message = "If a student fails " + out.course + ", " + countOf(count, "course") +
                      " (" + countOf(out.delayedCredits, "credit") + ") " +
                      (count == 1 ? "gets" : "get") + " delayed.";
    }
    return true;
}
