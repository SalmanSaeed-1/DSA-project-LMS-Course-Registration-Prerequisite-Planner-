#ifndef PLANNER_H
#define PLANNER_H

// Prerequisite planner: questions answered with the prerequisite graph.
//
//   Student
//     prerequisiteTree  the full chain below a course, each course marked
//                       passed / taking now / not passed        recursive DFS
//     checkCourse       can I take this course, and what is still needed
//                       before it (prerequisites first)         recursive DFS
//     eligibleCourses   courses whose prerequisites are all passed
//     planSemesters     semester-by-semester plan for the rest of the degree
//                       (or up to one target course), at most 18 credits a
//                       semester, prerequisites in earlier semesters
//                                                    Kahn's algorithm + queue
//   Admin
//     findCycle         any loop of prerequisites               DFS
//     curriculumOrder   every course after its prerequisites    DFS + stack
//     impactOfFailing   courses delayed if a course is failed   BFS + queue
//
// The planner only reads the data; it never changes registrations.

#include <string>

#include "ds/SinglyLinkedList.h"

class University;
class Student;

// Where a course in a prerequisite chain stands for one student.
enum class ChainStatus { Passed, TakingNow, NotPassed, NotChecked };

// One line of a prerequisite tree.
struct TreeLine {
    std::string code;
    int depth = 0;   // 0 = the course asked about, 1 = a direct prerequisite, ...
    ChainStatus status = ChainStatus::NotChecked;
};

// Result of checkCourse.
struct CourseCheck {
    bool alreadyPassed = false;
    bool takingNow = false;
    SinglyLinkedList<std::string> missingPrerequisites;   // direct ones, not passed
    SinglyLinkedList<std::string> stillNeeded;            // whole chain, not passed,
                                                          // prerequisites first
    std::string message;                                  // ready to show

    // All direct prerequisites passed and the course is not passed or being taken.
    bool eligible() const {
        return !alreadyPassed && !takingNow && missingPrerequisites.isEmpty();
    }
};

struct PlannedCourse {
    int semester = 0;   // 1 = next semester
    std::string code;
    int credits = 0;
};

// Result of planSemesters.
struct SemesterPlan {
    SinglyLinkedList<PlannedCourse> courses;   // in semester order
    int semesterCount = 0;                     // semesters left after this one
    int totalCredits = 0;
    bool complete = false;                     // every needed course was placed
    std::string message;

    int creditsInSemester(int semester) const;
};

// One course delayed by failing another.
struct DelayedCourse {
    std::string code;
    int steps = 0;   // 1 = needs the failed course directly
};

// Result of impactOfFailing.
struct ImpactReport {
    std::string course;
    SinglyLinkedList<DelayedCourse> delayed;   // nearest first (BFS order)
    int delayedCredits = 0;
    std::string message;
};

class Planner {
public:
    explicit Planner(const University& university);

    // ---- Student ----------------------------------------------------------

    // The prerequisite tree of a course, one line per course, depth first.
    // A course needed along two routes appears under each of them. With
    // student == nullptr nothing is marked. False if the course is unknown.
    bool prerequisiteTree(const std::string& courseCode, const Student* student,
                          SinglyLinkedList<TreeLine>& out, std::string& error) const;

    // The tree as indented text, e.g.
    //   AI202 Machine Learning [not passed]
    //     AI201 Introduction to Artificial Intelligence [passed]
    std::string formatTree(const SinglyLinkedList<TreeLine>& tree) const;

    bool checkCourse(const Student& student, const std::string& courseCode, CourseCheck& out,
                     std::string& error) const;

    // Courses the student has not passed or started whose prerequisites are
    // all passed, in catalogue order.
    void eligibleCourses(const Student& student, SinglyLinkedList<std::string>& out) const;

    // Plan every remaining course of the degree, or with a target course only
    // the target and the courses still needed before it. Courses the student
    // is taking now are assumed passed. False if the target is unknown.
    bool planSemesters(const Student& student, SemesterPlan& out, std::string& error,
                       const std::string& targetCourse = "") const;

    // "Semester 1 (16 credits): CS214, MT201, ..." one line per semester.
    std::string formatPlan(const SemesterPlan& plan) const;

    // ---- Admin ------------------------------------------------------------

    // True if a loop exists; `cycle` then holds it, e.g. A, B, C, A.
    bool findCycle(SinglyLinkedList<std::string>& cycle) const;

    // Every course after all of its prerequisites. False if there is a loop.
    bool curriculumOrder(SinglyLinkedList<std::string>& order) const;

    bool impactOfFailing(const std::string& courseCode, ImpactReport& out,
                         std::string& error) const;

    static const char* statusText(ChainStatus status);

private:
    ChainStatus statusOf(const Student* student, const std::string& code) const;

    void addTreeLines(int vertex, int depth, const Student* student,
                      SinglyLinkedList<TreeLine>& out) const;
    void collectNeeded(int vertex, const Student& student, bool* seen,
                       SinglyLinkedList<std::string>& out) const;
    void markNeeded(int vertex, const Student& student, bool* needed) const;

    const University& university;
};

#endif // PLANNER_H
