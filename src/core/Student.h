#ifndef STUDENT_H
#define STUDENT_H

// A student, with their current courses, waitlists and transcript.

#include <string>

#include "ds/SinglyLinkedList.h"

// One graded attempt at a course.
struct TranscriptEntry {
    std::string courseCode;
    std::string grade;   // letter grade, see Grades.h
    int credits = 0;
};

class Student {
public:
    std::string regNo;   // registration number, used to log in
    std::string name;

    SinglyLinkedList<std::string> enrolled;          // course codes this semester
    SinglyLinkedList<std::string> waitlisted;        // course codes waited on
    SinglyLinkedList<TranscriptEntry> transcript;    // oldest attempt first

    // The most recent attempt at a course, or nullptr if never taken. O(n)
    const TranscriptEntry* latestAttempt(const std::string& courseCode) const;

    // Passed = the latest attempt has a passing grade (a failed course can be
    // retaken, and the retake replaces the old grade).
    bool hasPassed(const std::string& courseCode) const;

    bool isEnrolled(const std::string& courseCode) const { return enrolled.contains(courseCode); }
    bool isWaitlisted(const std::string& courseCode) const { return waitlisted.contains(courseCode); }

    // CGPA over the latest attempt of every course taken. 0 if nothing graded.
    double cgpa() const;

    // Credits of passed courses (each course counted once).
    int creditsEarned() const;
};

#endif // STUDENT_H
