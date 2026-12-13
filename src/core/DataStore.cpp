#include "core/DataStore.h"

#include <filesystem>
#include <fstream>

#include "core/Grades.h"
#include "core/Password.h"
#include "core/TextUtil.h"
#include "core/University.h"
#include "ds/BST.h"
#include "ds/SinglyLinkedList.h"

namespace {

const int MAX_FIELDS = 6;

const char* const USERS_FILE = "users.txt";
const char* const STUDENTS_FILE = "students.txt";
const char* const COURSES_FILE = "courses.txt";
const char* const PREREQUISITES_FILE = "prerequisites.txt";
const char* const ENROLLMENTS_FILE = "enrollments.txt";
const char* const WAITLISTS_FILE = "waitlists.txt";
const char* const TRANSCRIPTS_FILE = "transcripts.txt";

std::string joinPath(const std::string& folder, const char* fileName) {
    return folder + "/" + fileName;
}

// ---------------------------------------------------------------------------
// Loading
// ---------------------------------------------------------------------------

// Read a data file line by line. Each record must have exactly fieldCount
// fields; they are trimmed and passed to handleRecord(fields, error).
template <typename Handler>
bool readRecords(const std::string& folder, const char* fileName, int fieldCount,
                 Handler handleRecord, std::string& error) {
    std::ifstream in(joinPath(folder, fileName));
    if (!in) {
        return true;   // missing file = no records
    }

    std::string fields[MAX_FIELDS];
    std::string line;
    int lineNumber = 0;
    while (std::getline(in, line)) {
        lineNumber++;
        std::string text = trim(line);
        if (text.empty() || text[0] == '#') {
            continue;
        }

        std::string where = std::string(fileName) + " line " + std::to_string(lineNumber) + ": ";
        int found = splitLine(text, '|', fields, MAX_FIELDS);
        if (found != fieldCount) {
            error = where + "expected " + std::to_string(fieldCount) +
                    " fields separated by |, found " + std::to_string(found) + ".";
            return false;
        }
        for (int i = 0; i < fieldCount; i++) {
            fields[i] = trim(fields[i]);
        }

        std::string recordError;
        if (!handleRecord(fields, recordError)) {
            error = where + recordError;
            return false;
        }
    }
    return true;
}

// The files keep password hashes, never the passwords themselves. An empty
// hash is an account that has no password yet (it cannot log in).
bool checkHash(const std::string& hash, std::string& err) {
    if (hash.empty() || isPasswordHash(hash)) {
        return true;
    }
    err = "password hash '" + hash + "' must be 16 hex digits (0-9, a-f).";
    return false;
}

bool loadUsers(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, USERS_FILE, 4, [&](const std::string f[], std::string& err) {
        if (!checkHash(f[3], err)) return false;
        User* user = nullptr;
        if (f[0] == "faculty") {
            user = university.addFaculty(f[1], f[2], err);
        } else if (f[0] == "admin") {
            user = university.addAdmin(f[1], f[2], err);
        } else {
            err = "role must be 'faculty' or 'admin', not '" + f[0] + "'.";
            return false;
        }
        if (user != nullptr) user->passwordHash = f[3];
        return user != nullptr;
    }, error);
}

bool loadStudents(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, STUDENTS_FILE, 3, [&](const std::string f[], std::string& err) {
        if (!checkHash(f[2], err)) return false;
        Student* student = university.addStudent(f[0], f[1], err);
        if (student != nullptr) student->passwordHash = f[2];
        return student != nullptr;
    }, error);
}

bool loadCourses(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, COURSES_FILE, 5, [&](const std::string f[], std::string& err) {
        int credits = 0;
        int capacity = 0;
        if (!parseInt(f[2], credits)) {
            err = "credits '" + f[2] + "' is not a number.";
            return false;
        }
        if (!parseInt(f[3], capacity)) {
            err = "capacity '" + f[3] + "' is not a number.";
            return false;
        }
        return university.addCourse(f[0], f[1], credits, capacity, f[4], err) != nullptr;
    }, error);
}

bool loadPrerequisites(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, PREREQUISITES_FILE, 2, [&](const std::string f[], std::string& err) {
        return university.addPrerequisite(f[0], f[1], err);
    }, error);
}

bool loadEnrollments(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, ENROLLMENTS_FILE, 2, [&](const std::string f[], std::string& err) {
        Course* course = university.findCourse(f[0]);
        Student* student = university.findStudent(f[1]);
        if (course == nullptr) {
            err = "unknown course " + f[0] + ".";
            return false;
        }
        if (student == nullptr) {
            err = "unknown student " + f[1] + ".";
            return false;
        }
        if (student->isEnrolled(course->code)) {
            err = "student " + f[1] + " is listed twice in " + course->code + ".";
            return false;
        }
        course->roster.insertAtTail(student->regNo);
        student->enrolled.insertAtTail(course->code);
        return true;
    }, error);
}

bool loadWaitlists(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, WAITLISTS_FILE, 2, [&](const std::string f[], std::string& err) {
        Course* course = university.findCourse(f[0]);
        Student* student = university.findStudent(f[1]);
        if (course == nullptr) {
            err = "unknown course " + f[0] + ".";
            return false;
        }
        if (student == nullptr) {
            err = "unknown student " + f[1] + ".";
            return false;
        }
        if (student->isWaitlisted(course->code)) {
            err = "student " + f[1] + " is listed twice on the " + course->code + " waitlist.";
            return false;
        }
        course->waitlist.enqueue(student->regNo);
        student->waitlisted.insertAtTail(course->code);
        return true;
    }, error);
}

bool loadTranscripts(University& university, const std::string& folder, std::string& error) {
    return readRecords(folder, TRANSCRIPTS_FILE, 4, [&](const std::string f[], std::string& err) {
        Student* student = university.findStudent(f[0]);
        Course* course = university.findCourse(f[1]);
        int credits = 0;
        if (student == nullptr) {
            err = "unknown student " + f[0] + ".";
            return false;
        }
        if (course == nullptr) {
            err = "unknown course " + f[1] + ".";
            return false;
        }
        if (!isValidGrade(f[2])) {
            err = "'" + f[2] + "' is not a valid grade.";
            return false;
        }
        if (!parseInt(f[3], credits) || credits < 1 || credits > 6) {
            err = "credits '" + f[3] + "' must be a number from 1 to 6.";
            return false;
        }
        student->transcript.insertAtTail(TranscriptEntry{course->code, f[2], credits});
        return true;
    }, error);
}

// ---------------------------------------------------------------------------
// Saving
// ---------------------------------------------------------------------------

// Open a file, write the header comment, let writeRecords fill it in.
template <typename Writer>
bool writeFile(const std::string& folder, const char* fileName, const char* header,
               Writer writeRecords, std::string& error) {
    std::string path = joinPath(folder, fileName);
    std::ofstream out(path);
    if (!out) {
        error = "Could not open " + path + " for writing.";
        return false;
    }
    out << header << "\n";
    writeRecords(out);
    out.flush();
    if (!out) {
        error = "Could not write " + path + ".";
        return false;
    }
    return true;
}

// Students sorted by registration number (BST in-order traversal).
void sortedStudents(const University& university, SinglyLinkedList<Student*>& out) {
    BST<std::string, Student*> byRegNo;
    university.students().forEach([&](const std::string& regNo, Student* student) {
        byRegNo.insert(regNo, student);
    });
    byRegNo.inOrder(out);
}

// Users sorted by username.
void sortedUsers(const University& university, SinglyLinkedList<User*>& out) {
    BST<std::string, User*> byUsername;
    university.users().forEach([&](const std::string& username, User* user) {
        byUsername.insert(username, user);
    });
    byUsername.inOrder(out);
}

}  // namespace

namespace DataStore {

bool load(University& university, const std::string& folder, std::string& error) {
    university.clear();
    bool ok = loadUsers(university, folder, error) &&
              loadStudents(university, folder, error) &&
              loadCourses(university, folder, error) &&
              loadPrerequisites(university, folder, error) &&
              loadEnrollments(university, folder, error) &&
              loadWaitlists(university, folder, error) &&
              loadTranscripts(university, folder, error);
    if (!ok) {
        university.clear();
    }
    return ok;
}

bool save(const University& university, const std::string& folder, std::string& error) {
    std::error_code fsError;
    std::filesystem::create_directories(folder, fsError);
    if (fsError) {
        error = "Could not create folder " + folder + ".";
        return false;
    }

    SinglyLinkedList<Student*> students;
    SinglyLinkedList<User*> users;
    sortedStudents(university, students);
    sortedUsers(university, users);
    const Graph& graph = university.prerequisites();

    return writeFile(folder, USERS_FILE,
               "# Faculty and admin accounts: role|username|name|password hash "
               "(role is faculty or admin)",
               [&](std::ofstream& out) {
                   for (auto* n = users.getHead(); n != nullptr; n = n->next) {
                       const User* user = n->data;
                       out << (user->role == Role::Admin ? "admin" : "faculty") << "|"
                           << user->username << "|" << user->name << "|"
                           << user->passwordHash << "\n";
                   }
               }, error) &&
           writeFile(folder, STUDENTS_FILE, "# Students: regNo|name|password hash",
               [&](std::ofstream& out) {
                   for (auto* n = students.getHead(); n != nullptr; n = n->next) {
                       out << n->data->regNo << "|" << n->data->name << "|"
                           << n->data->passwordHash << "\n";
                   }
               }, error) &&
           writeFile(folder, COURSES_FILE, "# Courses: code|title|credits|capacity|teacher",
               [&](std::ofstream& out) {
                   for (int i = 0; i < university.courseCount(); i++) {
                       const Course* c = university.courseAt(i);
                       out << c->code << "|" << c->title << "|" << c->credits << "|"
                           << c->capacity << "|" << c->teacher << "\n";
                   }
               }, error) &&
           writeFile(folder, PREREQUISITES_FILE,
               "# Prerequisites: course|prerequisite (the prerequisite must be passed first)",
               [&](std::ofstream& out) {
                   for (int i = 0; i < graph.getVertexCount(); i++) {
                       for (auto* n = graph.prerequisitesOf(i).getHead(); n; n = n->next) {
                           out << graph.codeOf(i) << "|" << graph.codeOf(n->data) << "\n";
                       }
                   }
               }, error) &&
           writeFile(folder, ENROLLMENTS_FILE, "# Class lists in registration order: course|regNo",
               [&](std::ofstream& out) {
                   for (int i = 0; i < university.courseCount(); i++) {
                       const Course* c = university.courseAt(i);
                       for (auto* n = c->roster.getHead(); n != nullptr; n = n->next) {
                           out << c->code << "|" << n->data << "\n";
                       }
                   }
               }, error) &&
           writeFile(folder, WAITLISTS_FILE, "# Waitlists, first in line first: course|regNo",
               [&](std::ofstream& out) {
                   for (int i = 0; i < university.courseCount(); i++) {
                       const Course* c = university.courseAt(i);
                       for (auto* n = c->waitlist.getFront(); n != nullptr; n = n->next) {
                           out << c->code << "|" << n->data << "\n";
                       }
                   }
               }, error) &&
           writeFile(folder, TRANSCRIPTS_FILE,
               "# Transcripts, oldest attempt first: regNo|course|grade|credits",
               [&](std::ofstream& out) {
                   for (auto* s = students.getHead(); s != nullptr; s = s->next) {
                       for (auto* t = s->data->transcript.getHead(); t; t = t->next) {
                           out << s->data->regNo << "|" << t->data.courseCode << "|"
                               << t->data.grade << "|" << t->data.credits << "\n";
                       }
                   }
               }, error);
}

}  // namespace DataStore
