#include "core/Registration.h"

#include "core/Course.h"
#include "core/Grades.h"
#include "core/Student.h"
#include "core/TextUtil.h"
#include "core/University.h"
#include "core/User.h"

namespace {

std::string describeStudent(const Student& student) {
    return student.name + " (" + student.regNo + ")";
}

// "CS102, MT111"
std::string joinCodes(const SinglyLinkedList<std::string>& codes) {
    std::string text;
    for (auto* node = codes.getHead(); node != nullptr; node = node->next) {
        if (!text.empty()) text += ", ";
        text += node->data;
    }
    return text;
}

// Join two sentences with a space, skipping empty ones.
std::string joinSentences(const std::string& first, const std::string& second) {
    if (first.empty()) return second;
    if (second.empty()) return first;
    return first + " " + second;
}

std::string creditsLine(int credits) {
    return "You now have " + std::to_string(credits) + " of " +
           std::to_string(University::MAX_CREDITS_PER_SEMESTER) + " credits.";
}

}  // namespace

// ---------------------------------------------------------------------------
// Eligibility
// ---------------------------------------------------------------------------

bool Eligibility::canRegister() const {
    return !alreadyPassed && !alreadyEnrolled && !alreadyWaitlisted &&
           missingPrerequisites.isEmpty() && !overCreditLimit;
}

std::string Eligibility::describeProblems() const {
    std::string text;
    if (alreadyPassed) {
        text = joinSentences(text, "You have already passed this course.");
    }
    if (alreadyEnrolled) {
        text = joinSentences(text, "You are already registered for this course.");
    }
    if (alreadyWaitlisted) {
        text = joinSentences(text, "You are already on the waitlist for this course.");
    }
    if (!missingPrerequisites.isEmpty()) {
        text = joinSentences(text, "Missing prerequisites: " + joinCodes(missingPrerequisites) + ".");
    }
    if (overCreditLimit) {
        text = joinSentences(text, "This would bring you to " + std::to_string(creditsAfter) +
                                       " credits; the limit is " +
                                       std::to_string(University::MAX_CREDITS_PER_SEMESTER) + ".");
    }
    return text;
}

// ---------------------------------------------------------------------------
// Setup and helpers
// ---------------------------------------------------------------------------

Registration::Registration(University& university) : university(university) {}

bool Registration::lookUp(const std::string& regNo, const std::string& courseCode,
                          Student*& student, Course*& course, ActionResult& result) const {
    student = university.findStudent(regNo);   // hash map lookup
    if (student == nullptr) {
        result.message = "No student with registration number " +
                         University::normalizeRegNo(regNo) + ".";
        return false;
    }
    course = university.findCourse(courseCode);   // hash map lookup
    if (course == nullptr) {
        result.message = "No course with code " + University::normalizeCode(courseCode) + ".";
        return false;
    }
    return true;
}

void Registration::checkEligibility(const Student& student, const Course& course,
                                    Eligibility& out) const {
    out.alreadyPassed = student.hasPassed(course.code);         // transcript (linked list)
    out.alreadyEnrolled = student.isEnrolled(course.code);      // enrolled list (linked list)
    out.alreadyWaitlisted = student.isWaitlisted(course.code);

    // Every prerequisite is read from the graph and checked as passed.
    out.missingPrerequisites.clear();
    const Graph& graph = university.prerequisites();
    int vertex = graph.indexOf(course.code);
    if (vertex != -1) {
        for (auto* node = graph.prerequisitesOf(vertex).getHead(); node; node = node->next) {
            const std::string& prerequisite = graph.codeOf(node->data);
            if (!student.hasPassed(prerequisite)) {
                out.missingPrerequisites.insertAtTail(prerequisite);
            }
        }
    }

    out.creditsNow = university.currentCredits(student);
    out.creditsAfter = out.creditsNow + course.credits;
    out.overCreditLimit =
        !out.alreadyEnrolled && out.creditsAfter > University::MAX_CREDITS_PER_SEMESTER;
}

bool Registration::canBePromoted(const Student& student, const Course& course) const {
    Eligibility eligibility;
    checkEligibility(student, course, eligibility);
    // Being on this waitlist is expected here, so it is not a problem.
    return !eligibility.alreadyPassed && !eligibility.alreadyEnrolled &&
           eligibility.missingPrerequisites.isEmpty() && !eligibility.overCreditLimit;
}

int Registration::waitlistPosition(const Student& student, const Course& course) const {
    return course.waitlist.positionOf(student.regNo);
}

void Registration::enroll(Student& student, Course& course) {
    course.roster.insertAtTail(student.regNo);      // class list (doubly linked list)
    student.enrolled.insertAtTail(course.code);     // student's enrolled list
}

void Registration::unenroll(Student& student, Course& course) {
    course.roster.removeValue(student.regNo);
    student.enrolled.removeValue(course.code);
}

void Registration::removeFromWaitlist(Student& student, Course& course) {
    course.waitlist.remove(student.regNo);
    student.waitlisted.removeValue(course.code);
}

void Registration::placeStudent(Student& student, Course& course, ActionResult& result) {
    if (!course.isFull()) {
        enroll(student, course);
        result.outcome = Outcome::Done;
        result.message = "Registered for " + course.code + " " + course.title + ". " +
                         creditsLine(university.currentCredits(student));
    } else {
        course.waitlist.enqueue(student.regNo);     // waitlist (queue)
        student.waitlisted.insertAtTail(course.code);
        result.outcome = Outcome::Waitlisted;
        result.waitlistPosition = course.waitlist.size();
        result.message = course.code + " is full, so you joined its waitlist at position " +
                         std::to_string(result.waitlistPosition) + ".";
    }
}

std::string Registration::fillFreeSeats(Course& course) {
    std::string moved;
    while (!course.isFull()) {
        // First eligible student, walking the waitlist from the front.
        Student* next = nullptr;
        for (auto* node = course.waitlist.getFront(); node != nullptr; node = node->next) {
            Student* candidate = university.findStudent(node->data);
            if (candidate != nullptr && canBePromoted(*candidate, course)) {
                next = candidate;
                break;
            }
        }
        if (next == nullptr) {
            break;
        }
        removeFromWaitlist(*next, course);
        enroll(*next, course);
        moved = joinSentences(moved, describeStudent(*next) +
                                         " was moved from the waitlist into " + course.code + ".");
    }
    return moved;
}

// ---------------------------------------------------------------------------
// Student actions
// ---------------------------------------------------------------------------

ActionResult Registration::registerCourse(const std::string& regNo, const std::string& courseCode) {
    ActionResult result;
    Student* student = nullptr;
    Course* course = nullptr;
    if (!lookUp(regNo, courseCode, student, course, result)) {
        return result;
    }

    Eligibility eligibility;
    checkEligibility(*student, *course, eligibility);
    if (!eligibility.canRegister()) {
        result.message = "Cannot register for " + course->code + ". " +
                         eligibility.describeProblems();
        return result;
    }

    placeStudent(*student, *course, result);
    ActionType type = (result.outcome == Outcome::Done) ? ActionType::Registered
                                                        : ActionType::Waitlisted;
    student->undoStack.push(UndoAction{type, course->code});   // undo stack (array)
    return result;
}

ActionResult Registration::dropCourse(const std::string& regNo, const std::string& courseCode) {
    ActionResult result;
    Student* student = nullptr;
    Course* course = nullptr;
    if (!lookUp(regNo, courseCode, student, course, result)) {
        return result;
    }
    if (!student->isEnrolled(course->code)) {
        result.message = "You are not registered for " + course->code + ".";
        return result;
    }

    unenroll(*student, *course);
    student->undoStack.push(UndoAction{ActionType::Dropped, course->code});
    result.outcome = Outcome::Done;
    result.message = joinSentences("Dropped " + course->code + ". " +
                                       creditsLine(university.currentCredits(*student)),
                                   fillFreeSeats(*course));
    return result;
}

ActionResult Registration::leaveWaitlist(const std::string& regNo, const std::string& courseCode) {
    ActionResult result;
    Student* student = nullptr;
    Course* course = nullptr;
    if (!lookUp(regNo, courseCode, student, course, result)) {
        return result;
    }
    if (!student->isWaitlisted(course->code)) {
        result.message = "You are not on the waitlist for " + course->code + ".";
        return result;
    }

    removeFromWaitlist(*student, *course);
    student->undoStack.push(UndoAction{ActionType::LeftWaitlist, course->code});
    result.outcome = Outcome::Done;
    result.message = "You left the waitlist for " + course->code + ".";
    return result;
}

ActionResult Registration::undoLastAction(const std::string& regNo) {
    ActionResult result;
    Student* student = university.findStudent(regNo);
    if (student == nullptr) {
        result.message = "No student with registration number " +
                         University::normalizeRegNo(regNo) + ".";
        return result;
    }

    UndoAction action;
    if (!student->undoStack.pop(action)) {
        result.message = "Nothing to undo.";
        return result;
    }
    Course* course = university.findCourse(action.courseCode);
    if (course == nullptr) {
        result.message = "Cannot undo: course " + action.courseCode + " no longer exists.";
        return result;
    }

    switch (action.type) {
        case ActionType::Registered:
            // Undo a registration = drop it (without recording a new action).
            if (!student->isEnrolled(course->code)) {
                result.message = "Cannot undo: you are no longer registered for " +
                                 course->code + ".";
                return result;
            }
            unenroll(*student, *course);
            result.outcome = Outcome::Done;
            result.message = joinSentences("Undo: removed your registration for " +
                                               course->code + ". " +
                                               creditsLine(university.currentCredits(*student)),
                                           fillFreeSeats(*course));
            return result;

        case ActionType::Waitlisted:
            // Undo joining a waitlist = leave it.
            if (student->isWaitlisted(course->code)) {
                removeFromWaitlist(*student, *course);
                result.outcome = Outcome::Done;
                result.message = "Undo: you left the waitlist for " + course->code + ".";
            } else if (student->isEnrolled(course->code)) {
                result.message = "Cannot undo: you were already moved from the waitlist into " +
                                 course->code + ". Drop the course if you do not want it.";
            } else {
                result.message = "Cannot undo: you are no longer on the waitlist for " +
                                 course->code + ".";
            }
            return result;

        case ActionType::Dropped:
        case ActionType::LeftWaitlist: {
            // Undo a drop / leave = register again. The rules are checked
            // again, and if the seat has gone the student joins the waitlist.
            Eligibility eligibility;
            checkEligibility(*student, *course, eligibility);
            if (!eligibility.canRegister()) {
                result.message = "Cannot undo: " + eligibility.describeProblems();
                return result;
            }
            placeStudent(*student, *course, result);
            result.message = "Undo: " + result.message;
            return result;
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// Admin action
// ---------------------------------------------------------------------------

ActionResult Registration::changeCapacity(const std::string& courseCode, int newCapacity) {
    ActionResult result;
    Course* course = university.findCourse(courseCode);
    if (course == nullptr) {
        result.message = "No course with code " + University::normalizeCode(courseCode) + ".";
        return result;
    }
    if (newCapacity < 1 || newCapacity > 500) {
        result.message = "Capacity must be between 1 and 500 seats.";
        return result;
    }
    if (newCapacity < course->seatsTaken()) {
        result.message = course->code + " already has " + std::to_string(course->seatsTaken()) +
                         " students registered, so its capacity cannot go below that.";
        return result;
    }

    int oldCapacity = course->capacity;
    course->capacity = newCapacity;
    result.outcome = Outcome::Done;
    result.message = joinSentences("Capacity of " + course->code + " changed from " +
                                       std::to_string(oldCapacity) + " to " +
                                       std::to_string(newCapacity) + ".",
                                   fillFreeSeats(*course));
    return result;
}

ActionResult Registration::deleteStudent(const std::string& regNo) {
    ActionResult result;
    Student* student = university.findStudent(regNo);
    if (student == nullptr) {
        result.message = "No student with registration number " +
                         University::normalizeRegNo(regNo) + ".";
        return result;
    }
    std::string description = describeStudent(*student);

    // Leave every waitlist first, so the student is not promoted into a seat
    // freed below.
    while (!student->waitlisted.isEmpty()) {
        std::string code = student->waitlisted.getHead()->data;
        student->waitlisted.deleteAtHead();
        Course* course = university.findCourse(code);
        if (course != nullptr) course->waitlist.remove(student->regNo);
    }

    std::string moved;
    while (!student->enrolled.isEmpty()) {
        std::string code = student->enrolled.getHead()->data;
        student->enrolled.deleteAtHead();
        Course* course = university.findCourse(code);
        if (course != nullptr) {
            course->roster.removeValue(student->regNo);
            moved = joinSentences(moved, fillFreeSeats(*course));
        }
    }

    std::string error;
    if (!university.removeStudent(student->regNo, error)) {
        result.message = error;
        return result;
    }
    result.outcome = Outcome::Done;
    result.message = joinSentences("Deleted student " + description + ".", moved);
    return result;
}

// ---------------------------------------------------------------------------
// Faculty action
// ---------------------------------------------------------------------------

ActionResult Registration::enterGrade(const std::string& teacherName,
                                      const std::string& courseCode, const std::string& regNo,
                                      const std::string& gradeIn) {
    ActionResult result;
    User* teacher = university.findUser(teacherName);
    if (teacher == nullptr || teacher->role != Role::Faculty) {
        result.message = "Only faculty members can enter grades.";
        return result;
    }
    Student* student = nullptr;
    Course* course = nullptr;
    if (!lookUp(regNo, courseCode, student, course, result)) {
        return result;
    }
    if (course->teacher != teacher->username) {
        result.message = "You do not teach " + course->code + ".";
        return result;
    }
    if (!student->isEnrolled(course->code)) {
        result.message = describeStudent(*student) + " is not on the class list of " +
                         course->code + ".";
        return result;
    }
    std::string grade = toUpper(trim(gradeIn));
    if (!isValidGrade(grade)) {
        result.message = "'" + grade + "' is not a valid grade. Use A, A-, B+, B, B-, C+, C, "
                         "C-, D+, D or F.";
        return result;
    }

    unenroll(*student, *course);
    student->transcript.insertAtTail(TranscriptEntry{course->code, grade, course->credits});
    result.outcome = Outcome::Done;
    result.message = "Grade " + grade + " entered for " + describeStudent(*student) + " in " +
                     course->code + ".";
    if (!isPassingGrade(grade)) {
        result.message += " The course was failed and can be taken again.";
    }
    return result;
}
