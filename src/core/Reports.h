#ifndef REPORTS_H
#define REPORTS_H

// Lists and reports, built by copying the data into an array and sorting it:
//
//   meritList     students by CGPA, highest first         merge sort
//   mostDemanded  courses by registered + waitlisted      insertion sort
//   fullSections  courses with no free seat               catalogue BST in-order
//   classList     registration order                      doubly linked list, forward
//                 latest first                            doubly linked list, backward
//                 alphabetical by name                    bubble sort
//   transcript    every graded attempt and the CGPA, as text or saved to a file
//
// Reports only read the data.

#include <string>

#include "ds/SinglyLinkedList.h"

class University;
class Student;
struct Course;

struct MeritEntry {
    int rank = 0;   // students with the same CGPA (to 2 decimals) share a rank
    const Student* student = nullptr;
    double cgpa = 0.0;
    int creditsEarned = 0;
};

struct CourseDemand {
    const Course* course = nullptr;
    int registered = 0;
    int waiting = 0;
    int demand() const { return registered + waiting; }
};

enum class ClassListOrder { RegistrationOrder, LatestFirst, Alphabetical };

class Reports {
public:
    explicit Reports(const University& university);

    // Students with at least one graded course, highest CGPA first. Equal
    // CGPAs: more credits earned first, then by registration number.
    void meritList(SinglyLinkedList<MeritEntry>& out) const;

    // Every course, highest demand first. Equal demand keeps catalogue order.
    void mostDemanded(SinglyLinkedList<CourseDemand>& out) const;

    // Courses with every seat taken, in catalogue order.
    void fullSections(SinglyLinkedList<CourseDemand>& out) const;

    bool classList(const std::string& courseCode, ClassListOrder order,
                   SinglyLinkedList<const Student*>& out, std::string& error) const;

    // The transcript as text: one line per attempt (older attempts replaced
    // by a retake are marked), credits earned and CGPA.
    std::string transcriptText(const Student& student) const;

    // Save transcriptText to <folder>/transcript_<regNo>.txt. `path` is set
    // to the file written.
    bool exportTranscript(const Student& student, const std::string& folder, std::string& path,
                          std::string& error) const;

    // "3.52"
    static std::string formatNumber(double value);

private:
    const University& university;
};

#endif // REPORTS_H
