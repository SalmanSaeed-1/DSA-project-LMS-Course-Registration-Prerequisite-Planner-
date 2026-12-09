#include "core/Reports.h"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "core/Course.h"
#include "core/Grades.h"
#include "core/Student.h"
#include "core/TextUtil.h"
#include "core/University.h"
#include "ds/Sorting.h"

namespace {

// CGPA in hundredths (3.5249 -> 352), so CGPAs that look the same also
// compare equal.
long hundredths(double value) { return std::lround(value * 100.0); }

// Text padded with spaces to `width` characters (at least one space after).
std::string padRight(const std::string& text, size_t width) {
    if (text.size() >= width) return text + " ";
    return text + std::string(width - text.size(), ' ');
}

}  // namespace

Reports::Reports(const University& university) : university(university) {}

std::string Reports::formatNumber(double value) {
    char buffer[32];
    std::snprintf(buffer, sizeof buffer, "%.2f", value);
    return buffer;
}

// ---------------------------------------------------------------------------
// Merit list (merge sort)
// ---------------------------------------------------------------------------

void Reports::meritList(SinglyLinkedList<MeritEntry>& out) const {
    out.clear();
    const int capacity = university.students().size();
    if (capacity == 0) {
        return;
    }

    // Copy the students with grades from the hash map into an array.
    MeritEntry* entries = new MeritEntry[capacity];
    int count = 0;
    university.students().forEach([&](const std::string&, Student* student) {
        if (!student->transcript.isEmpty()) {
            entries[count++] = MeritEntry{0, student, student->cgpa(), student->creditsEarned()};
        }
    });

    mergeSort(entries, count, [](const MeritEntry& a, const MeritEntry& b) {
        if (hundredths(a.cgpa) != hundredths(b.cgpa)) return hundredths(a.cgpa) > hundredths(b.cgpa);
        if (a.creditsEarned != b.creditsEarned) return a.creditsEarned > b.creditsEarned;
        return a.student->regNo < b.student->regNo;
    });

    for (int i = 0; i < count; i++) {
        bool tied = i > 0 && hundredths(entries[i].cgpa) == hundredths(entries[i - 1].cgpa);
        entries[i].rank = tied ? entries[i - 1].rank : i + 1;
        out.insertAtTail(entries[i]);
    }
    delete[] entries;
}

// ---------------------------------------------------------------------------
// Course reports
// ---------------------------------------------------------------------------

void Reports::mostDemanded(SinglyLinkedList<CourseDemand>& out) const {
    out.clear();
    SinglyLinkedList<Course*> catalogue;
    university.catalogue().inOrder(catalogue);   // sorted by code

    const int n = catalogue.size();
    CourseDemand* items = new CourseDemand[n > 0 ? n : 1];
    int i = 0;
    for (auto* node = catalogue.getHead(); node != nullptr; node = node->next, i++) {
        items[i] = CourseDemand{node->data, node->data->seatsTaken(), node->data->waitlist.size()};
    }

    insertionSort(items, n, [](const CourseDemand& a, const CourseDemand& b) {
        return a.demand() > b.demand();
    });

    for (int k = 0; k < n; k++) {
        out.insertAtTail(items[k]);
    }
    delete[] items;
}

void Reports::fullSections(SinglyLinkedList<CourseDemand>& out) const {
    out.clear();
    SinglyLinkedList<Course*> catalogue;
    university.catalogue().inOrder(catalogue);
    for (auto* node = catalogue.getHead(); node != nullptr; node = node->next) {
        const Course* course = node->data;
        if (course->isFull()) {
            out.insertAtTail(CourseDemand{course, course->seatsTaken(), course->waitlist.size()});
        }
    }
}

// ---------------------------------------------------------------------------
// Class lists
// ---------------------------------------------------------------------------

bool Reports::classList(const std::string& courseCode, ClassListOrder order,
                        SinglyLinkedList<const Student*>& out, std::string& error) const {
    out.clear();
    const Course* course = university.findCourse(courseCode);
    if (course == nullptr) {
        error = "No course with code " + University::normalizeCode(courseCode) + ".";
        return false;
    }

    switch (order) {
        case ClassListOrder::RegistrationOrder:
            // Doubly linked list, walked forward from the head.
            for (auto* node = course->roster.getHead(); node != nullptr; node = node->next) {
                const Student* student = university.findStudent(node->data);
                if (student != nullptr) out.insertAtTail(student);
            }
            break;

        case ClassListOrder::LatestFirst:
            // The same list walked backward from the tail.
            for (auto* node = course->roster.getTail(); node != nullptr; node = node->prev) {
                const Student* student = university.findStudent(node->data);
                if (student != nullptr) out.insertAtTail(student);
            }
            break;

        case ClassListOrder::Alphabetical: {
            // Copy into an array and bubble sort by name (ignoring case),
            // then registration number for students with the same name.
            const int n = course->roster.size();
            const Student** students = new const Student*[n > 0 ? n : 1];
            int count = 0;
            for (auto* node = course->roster.getHead(); node != nullptr; node = node->next) {
                const Student* student = university.findStudent(node->data);
                if (student != nullptr) students[count++] = student;
            }
            bubbleSort(students, count, [](const Student* a, const Student* b) {
                std::string nameA = toLower(a->name);
                std::string nameB = toLower(b->name);
                if (nameA != nameB) return nameA < nameB;
                return a->regNo < b->regNo;
            });
            for (int i = 0; i < count; i++) {
                out.insertAtTail(students[i]);
            }
            delete[] students;
            break;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Transcript
// ---------------------------------------------------------------------------

std::string Reports::transcriptText(const Student& student) const {
    std::string text = "Transcript of " + student.name + " (" + student.regNo + ")\n\n";

    if (student.transcript.isEmpty()) {
        text += "No graded courses yet.\n";
    } else {
        text += padRight("Course", 8) + padRight("Title", 42) + padRight("Credits", 9) +
                padRight("Grade", 7) + "Points\n";
        for (auto* node = student.transcript.getHead(); node != nullptr; node = node->next) {
            const TranscriptEntry& entry = node->data;
            const Course* course = university.findCourse(entry.courseCode);
            std::string line = padRight(entry.courseCode, 8) +
                               padRight(course != nullptr ? course->title : "", 42) +
                               padRight(std::to_string(entry.credits), 9) +
                               padRight(entry.grade, 7) + formatNumber(gradePoints(entry.grade));
            if (student.latestAttempt(entry.courseCode) != &entry) {
                line += "  (replaced by a later attempt)";
            }
            text += line + "\n";
        }
    }

    text += "\nCredits earned: " + std::to_string(student.creditsEarned()) + "\n";
    text += "CGPA: " + formatNumber(student.cgpa()) + "\n";

    if (!student.enrolled.isEmpty()) {
        std::string codes;
        for (auto* node = student.enrolled.getHead(); node != nullptr; node = node->next) {
            if (!codes.empty()) codes += ", ";
            codes += node->data;
        }
        text += "In progress: " + codes + "\n";
    }
    return text;
}

bool Reports::exportTranscript(const Student& student, const std::string& folder,
                               std::string& path, std::string& error) const {
    std::error_code fsError;
    std::filesystem::create_directories(folder, fsError);
    if (fsError) {
        error = "Could not create folder " + folder + ".";
        return false;
    }
    path = folder + "/transcript_" + student.regNo + ".txt";
    std::ofstream out(path);
    if (!out) {
        error = "Could not open " + path + " for writing.";
        return false;
    }
    out << transcriptText(student);
    out.flush();
    if (!out) {
        error = "Could not write " + path + ".";
        return false;
    }
    return true;
}
