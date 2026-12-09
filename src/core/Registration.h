#ifndef REGISTRATION_H
#define REGISTRATION_H

// Course registration rules, working on the data held by University.
//
//   register        Prerequisites passed, course not already passed, registered
//                   or waitlisted, and total credits within 18. Then the
//                   student gets a seat if one is free, otherwise joins the
//                   waitlist (queue) and is told their position.
//   drop / leave    Drop a course, or leave a waitlist.
//   promotion       Whenever a seat frees up, the first ELIGIBLE student on the
//                   waitlist is registered automatically. Students who no
//                   longer qualify (e.g. now over 18 credits) are skipped but
//                   keep their place.
//   undo            Reverses the student's last register / waitlist / drop /
//                   leave action, popped from the student's undo stack.
//   capacity        Admin changes the number of seats; new seats are filled
//                   from the waitlist.
//   grade entry     The course's teacher gives a student a grade: the course
//                   moves from the student's current courses to the
//                   transcript, and the student leaves the class list.
//   delete student  Admin removes a student: they leave every class list and
//                   waitlist (freed seats go to the waitlist) and the record
//                   is deleted.
//
// Every action returns an ActionResult with a message ready to show the user.

#include <string>

#include "ds/SinglyLinkedList.h"

class University;
class Student;
struct Course;

// Everything that stops a student from registering for a course. A full
// course is not a problem here: it means the waitlist, not a refusal.
struct Eligibility {
    bool alreadyPassed = false;
    bool alreadyEnrolled = false;
    bool alreadyWaitlisted = false;
    SinglyLinkedList<std::string> missingPrerequisites;
    int creditsNow = 0;     // credits registered this semester
    int creditsAfter = 0;   // credits if this course were added
    bool overCreditLimit = false;

    bool canRegister() const;

    // The problems as sentences, e.g. "Missing prerequisites: CS102, MT111."
    std::string describeProblems() const;
};

enum class Outcome { Done, Waitlisted, Failed };

struct ActionResult {
    Outcome outcome = Outcome::Failed;
    std::string message;
    int waitlistPosition = 0;   // set when the student joined a waitlist

    bool ok() const { return outcome != Outcome::Failed; }
};

class Registration {
public:
    explicit Registration(University& university);

    ActionResult registerCourse(const std::string& regNo, const std::string& courseCode);
    ActionResult dropCourse(const std::string& regNo, const std::string& courseCode);
    ActionResult leaveWaitlist(const std::string& regNo, const std::string& courseCode);
    ActionResult undoLastAction(const std::string& regNo);

    // Admin: set the number of seats. Cannot go below the students already
    // registered; extra seats are filled from the waitlist.
    ActionResult changeCapacity(const std::string& courseCode, int newCapacity);

    // Admin: delete a student, taking them off every class list and waitlist
    // first. Freed seats are filled from the waitlists.
    ActionResult deleteStudent(const std::string& regNo);

    // Faculty: grade a student on the class list of a course the teacher
    // teaches. Grading is done at the end of the semester, so the seat the
    // student leaves is NOT offered to the waitlist.
    ActionResult enterGrade(const std::string& teacher, const std::string& courseCode,
                            const std::string& regNo, const std::string& grade);

    void checkEligibility(const Student& student, const Course& course, Eligibility& out) const;

    // 1-based position on the course waitlist, or 0 if not waiting.
    int waitlistPosition(const Student& student, const Course& course) const;

private:
    // Look up the student and course; on failure fill result with a message.
    bool lookUp(const std::string& regNo, const std::string& courseCode, Student*& student,
                Course*& course, ActionResult& result) const;

    bool canBePromoted(const Student& student, const Course& course) const;

    // Give the student a seat if one is free, otherwise put them on the waitlist.
    void placeStudent(Student& student, Course& course, ActionResult& result);

    void enroll(Student& student, Course& course);
    void unenroll(Student& student, Course& course);
    void removeFromWaitlist(Student& student, Course& course);

    // Move eligible waitlisted students into free seats. Returns a sentence
    // for each student moved (empty if nobody moved).
    std::string fillFreeSeats(Course& course);

    University& university;
};

#endif // REGISTRATION_H
