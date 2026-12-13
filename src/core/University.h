#ifndef UNIVERSITY_H
#define UNIVERSITY_H

// Owns all the data of the system and keeps the data structures in step:
//
//   courses         array of Course*            course storage, in the order added
//   courseByCode    HashMap code -> Course*      O(1) course lookup
//   catalogueTree   BST code -> Course*          catalogue sorted by code, department search
//   graph           Graph of prerequisites       vertex i is courses[i]
//   studentByRegNo  HashMap regNo -> Student*    student login and lookup
//   userByName      HashMap username -> User*    faculty / admin login and lookup
//
// Every add function checks its input and returns nullptr (or false) with a
// message in `error` if something is wrong. Codes and usernames are
// normalised, so "cs101" finds CS101 and "Dr.Sana" finds dr.sana.

#include <string>

#include "core/Course.h"
#include "core/Student.h"
#include "core/User.h"
#include "ds/BST.h"
#include "ds/Graph.h"
#include "ds/HashMap.h"

class University {
public:
    static constexpr int MAX_CREDITS_PER_SEMESTER = 18;

    University();
    ~University();

    University(const University&) = delete;
    University& operator=(const University&) = delete;

    // Delete every course, student and user.
    void clear();

    // ---- People -----------------------------------------------------------
    User* addFaculty(const std::string& username, const std::string& name, std::string& error);
    User* addAdmin(const std::string& username, const std::string& name, std::string& error);
    Student* addStudent(const std::string& regNo, const std::string& name, std::string& error);

    User* findUser(const std::string& username) const;
    Student* findStudent(const std::string& regNo) const;

    // Delete a student record. Refused while the student is still on a class
    // list or waitlist: use Registration::deleteStudent, which takes them off
    // those first (and moves waitlisted students into the freed seats).
    bool removeStudent(const std::string& regNo, std::string& error);

    // Delete a faculty account. Refused while they still teach a course, so
    // every course always has a teacher (see setTeacher).
    bool removeFaculty(const std::string& username, std::string& error);

    const HashMap<std::string, User*>& users() const { return userByName; }
    const HashMap<std::string, Student*>& students() const { return studentByRegNo; }
    int countUsers(Role role) const;

    // ---- Passwords and login ----------------------------------------------
    // Store a new password for an account (as a hash, see Password.h).
    // Refused if the account does not exist or the password breaks the rules.
    bool setStudentPassword(const std::string& regNo, const std::string& password,
                            std::string& error);
    bool setUserPassword(const std::string& username, const std::string& password,
                         std::string& error);

    // The account with this id and password (hash map lookup, then the
    // password's hash is compared with the stored one), or nullptr with a
    // message. The message does not say whether the id or the password was
    // wrong, so nobody can find out which accounts exist by guessing.
    Student* loginStudent(const std::string& regNo, const std::string& password,
                          std::string& error) const;
    User* loginUser(const std::string& username, const std::string& password, Role role,
                    std::string& error) const;

    // ---- Courses ----------------------------------------------------------
    Course* addCourse(const std::string& code, const std::string& title, int credits,
                      int capacity, const std::string& teacher, std::string& error);
    Course* findCourse(const std::string& code) const;

    // Give a course to another faculty member.
    bool setTeacher(const std::string& courseCode, const std::string& username,
                    std::string& error);

    int courseCount() const { return numCourses; }
    // Same index as the course's vertex in the prerequisite graph.
    Course* courseAt(int index) const { return courses[index]; }

    const BST<std::string, Course*>& catalogue() const { return catalogueTree; }

    // ---- Prerequisites ----------------------------------------------------
    // Refused if either course is missing, it is the same course, the edge
    // already exists, or it would create a loop of prerequisites.
    bool addPrerequisite(const std::string& course, const std::string& prerequisite,
                         std::string& error);
    const Graph& prerequisites() const { return graph; }

    // ---- Helpers ----------------------------------------------------------
    // Total credits of the courses a student is enrolled in this semester.
    int currentCredits(const Student& student) const;

    static std::string normalizeCode(const std::string& code);
    static std::string normalizeUsername(const std::string& username);
    static std::string normalizeRegNo(const std::string& regNo);

private:
    User* addUser(const std::string& username, const std::string& name, Role role,
                  std::string& error);
    void growCourses();

    Course** courses;
    int numCourses;
    int courseCapacity;

    HashMap<std::string, Course*> courseByCode;
    BST<std::string, Course*> catalogueTree;
    Graph graph;

    HashMap<std::string, Student*> studentByRegNo;
    HashMap<std::string, User*> userByName;
};

#endif // UNIVERSITY_H
