// Tests for course registration: eligibility, waitlists, promotion, undo and
// capacity changes.

#include <string>

#include "TestUtil.h"
#include "core/DataStore.h"
#include "core/Registration.h"
#include "core/University.h"

static bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

// A small university where every case can be set up exactly:
//   CS101 (4 cr, 30 seats)   CS102 (4 cr, 1 seat, needs CS101)   MT101 (3 cr)
//   XX601..XX603 (6 cr each, to reach the 18-credit limit quickly)
// Amina, Babar, Dua and Ehsan have passed CS101; Chand has passed nothing.
static void buildSmallUniversity(University& uni) {
    std::string e;
    uni.addFaculty("t", "Test Teacher", e);
    uni.addCourse("CS101", "Programming", 4, 30, "t", e);
    uni.addCourse("CS102", "Object Oriented Programming", 4, 1, "t", e);
    uni.addCourse("MT101", "Calculus", 3, 30, "t", e);
    uni.addCourse("XX601", "Big Course One", 6, 30, "t", e);
    uni.addCourse("XX602", "Big Course Two", 6, 30, "t", e);
    uni.addCourse("XX603", "Big Course Three", 6, 30, "t", e);
    uni.addPrerequisite("CS102", "CS101", e);

    const char* passedCS101[][2] = {
        {"2024001", "Amina"}, {"2024002", "Babar"}, {"2024004", "Dua"}, {"2024005", "Ehsan"}};
    for (auto& person : passedCS101) {
        Student* student = uni.addStudent(person[0], person[1], e);
        student->transcript.insertAtTail(TranscriptEntry{"CS101", "B", 4});
    }
    uni.addStudent("2024003", "Chand", e);
}

static void testRegisterRules() {
    std::cout << "Registration rules\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);

    ActionResult r = reg.registerCourse("9999999", "CS101");
    CHECK(!r.ok() && contains(r.message, "No student"));
    r = reg.registerCourse("2024001", "ZZ999");
    CHECK(!r.ok() && contains(r.message, "No course with code ZZ999"));

    // Missing prerequisite.
    r = reg.registerCourse("2024003", "CS102");
    CHECK(!r.ok() && contains(r.message, "Missing prerequisites: CS101"));
    CHECK(!uni.findStudent("2024003")->isEnrolled("CS102"));

    // Already passed.
    r = reg.registerCourse("2024001", "cs101");
    CHECK(!r.ok() && contains(r.message, "already passed"));

    // Success: seat taken, both lists updated, credits reported.
    r = reg.registerCourse("2024001", "CS102");
    CHECK(r.outcome == Outcome::Done);
    CHECK(contains(r.message, "Registered for CS102") && contains(r.message, "4 of 18 credits"));
    CHECK(uni.findCourse("CS102")->roster.contains("2024001"));
    CHECK(uni.findStudent("2024001")->isEnrolled("CS102"));

    // Already registered.
    r = reg.registerCourse("2024001", "CS102");
    CHECK(!r.ok() && contains(r.message, "already registered"));

    // Full section: waitlist with positions.
    r = reg.registerCourse("2024002", "CS102");
    CHECK(r.outcome == Outcome::Waitlisted && r.waitlistPosition == 1);
    CHECK(contains(r.message, "waitlist at position 1"));
    r = reg.registerCourse("2024004", "CS102");
    CHECK(r.outcome == Outcome::Waitlisted && r.waitlistPosition == 2);
    CHECK(reg.waitlistPosition(*uni.findStudent("2024004"), *uni.findCourse("CS102")) == 2);
    r = reg.registerCourse("2024002", "CS102");
    CHECK(!r.ok() && contains(r.message, "already on the waitlist"));

    // 18-credit limit: 6 + 6 + 6 = 18 is fine, one more course is not.
    CHECK(reg.registerCourse("2024003", "XX601").ok());
    CHECK(reg.registerCourse("2024003", "XX602").ok());
    CHECK(reg.registerCourse("2024003", "XX603").ok());
    CHECK(uni.currentCredits(*uni.findStudent("2024003")) == 18);
    r = reg.registerCourse("2024003", "MT101");
    CHECK(!r.ok() && contains(r.message, "21 credits"));

    // Several problems are all reported.
    Eligibility eligibility;
    reg.checkEligibility(*uni.findStudent("2024003"), *uni.findCourse("CS102"), eligibility);
    CHECK(!eligibility.canRegister());
    CHECK(eligibility.missingPrerequisites.size() == 1 && eligibility.overCreditLimit);
    CHECK(contains(eligibility.describeProblems(), "Missing prerequisites") &&
          contains(eligibility.describeProblems(), "22 credits"));
}

static void testDropAndPromotion() {
    std::cout << "Drop and automatic promotion\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);
    Course* cs102 = uni.findCourse("CS102");

    reg.registerCourse("2024001", "CS102");   // takes the only seat
    reg.registerCourse("2024002", "CS102");   // waitlist 1
    reg.registerCourse("2024004", "CS102");   // waitlist 2

    ActionResult r = reg.dropCourse("2024003", "CS102");
    CHECK(!r.ok() && contains(r.message, "not registered"));

    // Amina drops: Babar (first in line) is moved in automatically.
    r = reg.dropCourse("2024001", "CS102");
    CHECK(r.outcome == Outcome::Done);
    CHECK(contains(r.message, "Dropped CS102"));
    CHECK(contains(r.message, "Babar (2024002) was moved from the waitlist into CS102"));
    CHECK(!uni.findStudent("2024001")->isEnrolled("CS102"));
    CHECK(uni.findStudent("2024002")->isEnrolled("CS102"));
    CHECK(!uni.findStudent("2024002")->isWaitlisted("CS102"));
    CHECK(cs102->waitlist.positionOf("2024004") == 1);   // Dua moved up
    CHECK(walkForward(cs102->roster.getHead()) == "2024002");
}

static void testPromotionSkipsIneligible() {
    std::cout << "Promotion skips students who no longer qualify\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);
    Course* cs102 = uni.findCourse("CS102");

    reg.registerCourse("2024001", "CS102");   // Amina has the seat
    // Dua joins the waitlist with 12 credits (12 + 4 = 16 fits) ...
    reg.registerCourse("2024004", "XX601");
    reg.registerCourse("2024004", "XX602");
    CHECK(reg.registerCourse("2024004", "CS102").outcome == Outcome::Waitlisted);
    // ... then registers 6 more credits, so CS102 would now take her to 22.
    reg.registerCourse("2024004", "XX603");
    reg.registerCourse("2024005", "CS102");   // Ehsan is second in line

    ActionResult r = reg.dropCourse("2024001", "CS102");
    CHECK(contains(r.message, "Ehsan (2024005) was moved"));
    CHECK(uni.findStudent("2024005")->isEnrolled("CS102"));
    CHECK(!uni.findStudent("2024004")->isEnrolled("CS102"));
    CHECK(cs102->waitlist.positionOf("2024004") == 1);   // Dua keeps her place

    // Nobody eligible is waiting: the seat stays empty.
    reg.dropCourse("2024005", "CS102");
    CHECK(cs102->seatsTaken() == 0);
    CHECK(cs102->waitlist.positionOf("2024004") == 1);
}

static void testLeaveWaitlist() {
    std::cout << "Leave a waitlist\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);
    Course* cs102 = uni.findCourse("CS102");

    reg.registerCourse("2024001", "CS102");
    reg.registerCourse("2024002", "CS102");
    reg.registerCourse("2024004", "CS102");

    ActionResult r = reg.leaveWaitlist("2024001", "CS102");
    CHECK(!r.ok() && contains(r.message, "not on the waitlist"));

    r = reg.leaveWaitlist("2024002", "CS102");
    CHECK(r.ok());
    CHECK(!uni.findStudent("2024002")->isWaitlisted("CS102"));
    CHECK(cs102->waitlist.positionOf("2024002") == 0);
    CHECK(cs102->waitlist.positionOf("2024004") == 1);
}

static void testUndo() {
    std::cout << "Undo\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);
    Student* amina = uni.findStudent("2024001");
    Student* babar = uni.findStudent("2024002");
    Course* cs102 = uni.findCourse("CS102");

    ActionResult r = reg.undoLastAction("2024001");
    CHECK(!r.ok() && r.message == "Nothing to undo.");

    // Undo is last-in first-out: MT101 is undone before XX601.
    reg.registerCourse("2024001", "XX601");
    reg.registerCourse("2024001", "MT101");
    r = reg.undoLastAction("2024001");
    CHECK(r.ok() && contains(r.message, "removed your registration for MT101"));
    CHECK(!amina->isEnrolled("MT101") && amina->isEnrolled("XX601"));
    r = reg.undoLastAction("2024001");
    CHECK(r.ok() && !amina->isEnrolled("XX601"));

    // Undo a drop while the seat is still free: registered again.
    reg.registerCourse("2024001", "CS102");
    reg.dropCourse("2024001", "CS102");
    r = reg.undoLastAction("2024001");
    CHECK(r.outcome == Outcome::Done && amina->isEnrolled("CS102"));

    // Undo joining a waitlist: leaves it.
    reg.registerCourse("2024002", "CS102");
    CHECK(babar->isWaitlisted("CS102"));
    r = reg.undoLastAction("2024002");
    CHECK(r.ok() && !babar->isWaitlisted("CS102") && cs102->waitlist.isEmpty());

    // Undo leaving a waitlist: back in the queue.
    reg.registerCourse("2024002", "CS102");
    reg.leaveWaitlist("2024002", "CS102");
    r = reg.undoLastAction("2024002");
    CHECK(r.outcome == Outcome::Waitlisted && babar->isWaitlisted("CS102"));

    // Undo a drop after the seat went to the waitlist: the student joins the
    // waitlist instead of taking the seat back.
    r = reg.dropCourse("2024001", "CS102");   // Babar is moved in
    CHECK(babar->isEnrolled("CS102"));
    r = reg.undoLastAction("2024001");
    CHECK(r.outcome == Outcome::Waitlisted && amina->isWaitlisted("CS102"));
    CHECK(contains(r.message, "Undo: CS102 is full"));

    // Babar's undo stack now holds only his first action, "joined the CS102
    // waitlist". He has since been moved into the course, so that action
    // cannot be undone any more, and he stays registered.
    r = reg.undoLastAction("2024002");
    CHECK(!r.ok() && contains(r.message, "already moved from the waitlist"));
    CHECK(babar->isEnrolled("CS102"));

    // Babar drops CS102 (Amina, waiting, is moved back in), then undoes the
    // drop: his seat is gone, so he goes on the waitlist.
    r = reg.dropCourse("2024002", "CS102");
    CHECK(contains(r.message, "Amina (2024001) was moved"));
    r = reg.undoLastAction("2024002");
    CHECK(r.outcome == Outcome::Waitlisted && babar->isWaitlisted("CS102"));
}

static void testUndoRegistrationPromotes() {
    std::cout << "Undoing a registration fills the seat from the waitlist\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);

    reg.registerCourse("2024001", "CS102");
    reg.registerCourse("2024002", "CS102");   // waiting
    ActionResult r = reg.undoLastAction("2024001");
    CHECK(r.ok() && contains(r.message, "Babar (2024002) was moved"));
    CHECK(uni.findStudent("2024002")->isEnrolled("CS102"));
}

static void testChangeCapacity() {
    std::cout << "Capacity changes\n";
    University uni;
    buildSmallUniversity(uni);
    Registration reg(uni);
    Course* cs102 = uni.findCourse("CS102");

    reg.registerCourse("2024001", "CS102");
    reg.registerCourse("2024002", "CS102");
    reg.registerCourse("2024004", "CS102");

    ActionResult r = reg.changeCapacity("CS999", 5);
    CHECK(!r.ok());
    r = reg.changeCapacity("CS102", 0);
    CHECK(!r.ok());

    // Raising capacity moves both waiting students in.
    r = reg.changeCapacity("cs102", 3);
    CHECK(r.ok() && contains(r.message, "changed from 1 to 3"));
    CHECK(contains(r.message, "Babar (2024002)") && contains(r.message, "Dua (2024004)"));
    CHECK(cs102->seatsTaken() == 3 && cs102->waitlist.isEmpty());
    CHECK(walkForward(cs102->roster.getHead()) == "2024001,2024002,2024004");

    // Cannot go below the students already registered.
    r = reg.changeCapacity("CS102", 2);
    CHECK(!r.ok() && contains(r.message, "already has 3 students"));
    CHECK(cs102->capacity == 3);
}

static void testSampleDataWaitlist() {
    std::cout << "Sample data: AI201 waitlist\n";
    University uni;
    std::string error;
    if (!DataStore::load(uni, LMS_SAMPLE_DATA_DIR, error)) {
        CHECK(false);
        return;
    }
    Registration reg(uni);
    Course* ai201 = uni.findCourse("AI201");

    // Maryam asks for AI201 again: she is already waiting at position 2.
    ActionResult r = reg.registerCourse("2023105", "AI201");
    CHECK(!r.ok() && contains(r.message, "already on the waitlist"));

    // Zainab drops AI201: Bilal Khan is first in line and eligible.
    r = reg.dropCourse("2023101", "AI201");
    CHECK(contains(r.message, "Bilal Khan (2023104) was moved from the waitlist into AI201"));
    CHECK(uni.findStudent("2023104")->isEnrolled("AI201"));
    CHECK(ai201->waitlist.positionOf("2023105") == 1);
    CHECK(uni.currentCredits(*uni.findStudent("2023104")) == 16);

    // Ali Raza cannot take AI201: he has not passed CS102 yet.
    r = reg.registerCourse("2024101", "AI201");
    CHECK(!r.ok() && contains(r.message, "Missing prerequisites: CS102"));
}

void runRegistrationTests() {
    testRegisterRules();
    testDropAndPromotion();
    testPromotionSkipsIneligible();
    testLeaveWaitlist();
    testUndo();
    testUndoRegistrationPromotes();
    testChangeCapacity();
    testSampleDataWaitlist();
}
