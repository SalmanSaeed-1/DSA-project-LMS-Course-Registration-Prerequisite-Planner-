#include "core/Student.h"

#include "core/Grades.h"

using TranscriptNode = SinglyLinkedList<TranscriptEntry>::Node;

// True if no later entry in the transcript is for the same course.
static bool isLatestAttempt(const TranscriptNode* node) {
    for (const TranscriptNode* later = node->next; later != nullptr; later = later->next) {
        if (later->data.courseCode == node->data.courseCode) {
            return false;
        }
    }
    return true;
}

const TranscriptEntry* Student::latestAttempt(const std::string& courseCode) const {
    const TranscriptEntry* latest = nullptr;
    for (const TranscriptNode* node = transcript.getHead(); node != nullptr; node = node->next) {
        if (node->data.courseCode == courseCode) {
            latest = &node->data;
        }
    }
    return latest;
}

bool Student::hasPassed(const std::string& courseCode) const {
    const TranscriptEntry* attempt = latestAttempt(courseCode);
    return attempt != nullptr && isPassingGrade(attempt->grade);
}

double Student::cgpa() const {
    double totalPoints = 0.0;
    int totalCredits = 0;
    for (const TranscriptNode* node = transcript.getHead(); node != nullptr; node = node->next) {
        if (isLatestAttempt(node)) {
            totalPoints += gradePoints(node->data.grade) * node->data.credits;
            totalCredits += node->data.credits;
        }
    }
    return totalCredits == 0 ? 0.0 : totalPoints / totalCredits;
}

int Student::creditsEarned() const {
    int earned = 0;
    for (const TranscriptNode* node = transcript.getHead(); node != nullptr; node = node->next) {
        if (isLatestAttempt(node) && isPassingGrade(node->data.grade)) {
            earned += node->data.credits;
        }
    }
    return earned;
}
