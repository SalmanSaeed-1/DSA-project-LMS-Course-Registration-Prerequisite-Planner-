#include "core/University.h"

#include "core/Password.h"
#include "core/TextUtil.h"

University::University() : courses(nullptr), numCourses(0), courseCapacity(16) {
    courses = new Course*[courseCapacity];
}

University::~University() {
    clear();
    delete[] courses;
}

void University::clear() {
    for (int i = 0; i < numCourses; i++) {
        delete courses[i];
    }
    numCourses = 0;
    courseByCode.clear();
    catalogueTree.clear();
    graph.clear();

    studentByRegNo.forEach([](const std::string&, Student* student) { delete student; });
    studentByRegNo.clear();

    userByName.forEach([](const std::string&, User* user) { delete user; });
    userByName.clear();
}

// ---------------------------------------------------------------------------
// Normalising input
// ---------------------------------------------------------------------------

std::string University::normalizeCode(const std::string& code) { return toUpper(trim(code)); }

std::string University::normalizeUsername(const std::string& username) {
    return toLower(trim(username));
}

std::string University::normalizeRegNo(const std::string& regNo) { return trim(regNo); }

// ---------------------------------------------------------------------------
// People
// ---------------------------------------------------------------------------

User* University::addUser(const std::string& usernameIn, const std::string& nameIn, Role role,
                          std::string& error) {
    std::string username = normalizeUsername(usernameIn);
    std::string name = trim(nameIn);

    if (!isValidUsername(username)) {
        error = "Username '" + username +
                "' must start with a letter and use only letters, digits, '.' or '_'.";
        return nullptr;
    }
    if (name.empty() || !isValidField(name)) {
        error = "Name must not be empty or contain '|'.";
        return nullptr;
    }
    if (userByName.contains(username)) {
        error = "Username '" + username + "' is already taken.";
        return nullptr;
    }

    User* user = new User;
    user->username = username;
    user->name = name;
    user->role = role;
    userByName.insert(username, user);
    return user;
}

User* University::addFaculty(const std::string& username, const std::string& name,
                             std::string& error) {
    return addUser(username, name, Role::Faculty, error);
}

User* University::addAdmin(const std::string& username, const std::string& name,
                           std::string& error) {
    return addUser(username, name, Role::Admin, error);
}

Student* University::addStudent(const std::string& regNoIn, const std::string& nameIn,
                                std::string& error) {
    std::string regNo = normalizeRegNo(regNoIn);
    std::string name = trim(nameIn);

    if (!isValidRegNo(regNo)) {
        error = "Registration number '" + regNo + "' must be 4 to 12 digits.";
        return nullptr;
    }
    if (name.empty() || !isValidField(name)) {
        error = "Name must not be empty or contain '|'.";
        return nullptr;
    }
    if (studentByRegNo.contains(regNo)) {
        error = "A student with registration number " + regNo + " already exists.";
        return nullptr;
    }

    Student* student = new Student;
    student->regNo = regNo;
    student->name = name;
    studentByRegNo.insert(regNo, student);
    return student;
}

User* University::findUser(const std::string& username) const {
    User* const* user = userByName.find(normalizeUsername(username));
    return user == nullptr ? nullptr : *user;
}

Student* University::findStudent(const std::string& regNo) const {
    Student* const* student = studentByRegNo.find(normalizeRegNo(regNo));
    return student == nullptr ? nullptr : *student;
}

bool University::removeStudent(const std::string& regNoIn, std::string& error) {
    std::string regNo = normalizeRegNo(regNoIn);
    Student* student = findStudent(regNo);
    if (student == nullptr) {
        error = "No student with registration number " + regNo + ".";
        return false;
    }
    if (!student->enrolled.isEmpty() || !student->waitlisted.isEmpty()) {
        error = student->name + " is still registered or waitlisted for courses.";
        return false;
    }
    studentByRegNo.remove(regNo);
    delete student;
    return true;
}

bool University::removeFaculty(const std::string& usernameIn, std::string& error) {
    std::string username = normalizeUsername(usernameIn);
    User* user = findUser(username);
    if (user == nullptr || user->role != Role::Faculty) {
        error = "'" + username + "' is not a faculty member.";
        return false;
    }
    if (!user->courses.isEmpty()) {
        std::string codes;
        for (auto* node = user->courses.getHead(); node != nullptr; node = node->next) {
            if (!codes.empty()) codes += ", ";
            codes += node->data;
        }
        error = user->name + " still teaches " + codes +
                ". Give these courses to another teacher first.";
        return false;
    }
    userByName.remove(username);
    delete user;
    return true;
}

int University::countUsers(Role role) const {
    int count = 0;
    userByName.forEach([&](const std::string&, User* user) {
        if (user->role == role) count++;
    });
    return count;
}

// ---------------------------------------------------------------------------
// Passwords and login
// ---------------------------------------------------------------------------

bool University::setStudentPassword(const std::string& regNo, const std::string& password,
                                    std::string& error) {
    Student* student = findStudent(regNo);
    if (student == nullptr) {
        error = "No student with registration number " + normalizeRegNo(regNo) + ".";
        return false;
    }
    if (!isValidPassword(password, error)) {
        return false;
    }
    student->passwordHash = hashPassword(student->regNo, password);
    return true;
}

bool University::setUserPassword(const std::string& username, const std::string& password,
                                 std::string& error) {
    User* user = findUser(username);
    if (user == nullptr) {
        error = "No account with username " + normalizeUsername(username) + ".";
        return false;
    }
    if (!isValidPassword(password, error)) {
        return false;
    }
    user->passwordHash = hashPassword(user->username, password);
    return true;
}

Student* University::loginStudent(const std::string& regNo, const std::string& password,
                                  std::string& error) const {
    Student* student = findStudent(regNo);   // O(1) hash map lookup
    if (student != nullptr && student->passwordHash.empty()) {
        error = "This account has no password yet. Ask the administrator to set one.";
        return nullptr;
    }
    if (student == nullptr || hashPassword(student->regNo, password) != student->passwordHash) {
        error = "Wrong registration number or password.";
        return nullptr;
    }
    return student;
}

User* University::loginUser(const std::string& username, const std::string& password, Role role,
                            std::string& error) const {
    User* user = findUser(username);   // O(1) hash map lookup
    if (user != nullptr && user->role != role) {
        user = nullptr;   // e.g. a teacher who picked "Admin"
    }
    if (user != nullptr && user->passwordHash.empty()) {
        error = "This account has no password yet. Ask the administrator to set one.";
        return nullptr;
    }
    if (user == nullptr || hashPassword(user->username, password) != user->passwordHash) {
        error = std::string("Wrong username or password for a ") +
                (role == Role::Admin ? "admin" : "faculty") + " account.";
        return nullptr;
    }
    return user;
}

// ---------------------------------------------------------------------------
// Courses
// ---------------------------------------------------------------------------

void University::growCourses() {
    int newCapacity = courseCapacity * 2;
    Course** bigger = new Course*[newCapacity];
    for (int i = 0; i < numCourses; i++) {
        bigger[i] = courses[i];
    }
    delete[] courses;
    courses = bigger;
    courseCapacity = newCapacity;
}

Course* University::addCourse(const std::string& codeIn, const std::string& titleIn, int credits,
                              int capacity, const std::string& teacherIn, std::string& error) {
    std::string code = normalizeCode(codeIn);
    std::string title = trim(titleIn);
    std::string teacherName = normalizeUsername(teacherIn);

    if (!isValidCourseCode(code)) {
        error = "Course code '" + code + "' must be letters followed by digits, e.g. CS101.";
        return nullptr;
    }
    if (title.empty() || !isValidField(title)) {
        error = "Course title must not be empty or contain '|'.";
        return nullptr;
    }
    if (credits < 1 || credits > 6) {
        error = "Credits must be between 1 and 6.";
        return nullptr;
    }
    if (capacity < 1 || capacity > 500) {
        error = "Capacity must be between 1 and 500 seats.";
        return nullptr;
    }
    if (courseByCode.contains(code)) {
        error = "Course " + code + " already exists.";
        return nullptr;
    }
    User* teacher = findUser(teacherName);
    if (teacher == nullptr || teacher->role != Role::Faculty) {
        error = "'" + teacherName + "' is not a faculty member.";
        return nullptr;
    }

    Course* course = new Course;
    course->code = code;
    course->title = title;
    course->credits = credits;
    course->capacity = capacity;
    course->teacher = teacherName;

    if (numCourses == courseCapacity) {
        growCourses();
    }
    courses[numCourses++] = course;   // index == graph vertex index below
    courseByCode.insert(code, course);
    catalogueTree.insert(code, course);
    graph.addVertex(code);
    teacher->courses.insertAtTail(code);
    return course;
}

Course* University::findCourse(const std::string& code) const {
    Course* const* course = courseByCode.find(normalizeCode(code));
    return course == nullptr ? nullptr : *course;
}

bool University::setTeacher(const std::string& courseCode, const std::string& usernameIn,
                            std::string& error) {
    Course* course = findCourse(courseCode);
    if (course == nullptr) {
        error = "No course with code " + normalizeCode(courseCode) + ".";
        return false;
    }
    std::string username = normalizeUsername(usernameIn);
    User* teacher = findUser(username);
    if (teacher == nullptr || teacher->role != Role::Faculty) {
        error = "'" + username + "' is not a faculty member.";
        return false;
    }
    if (course->teacher == username) {
        return true;
    }
    User* oldTeacher = findUser(course->teacher);
    if (oldTeacher != nullptr) {
        oldTeacher->courses.removeValue(course->code);
    }
    teacher->courses.insertAtTail(course->code);
    course->teacher = username;
    return true;
}

// ---------------------------------------------------------------------------
// Prerequisites
// ---------------------------------------------------------------------------

bool University::addPrerequisite(const std::string& courseIn, const std::string& prerequisiteIn,
                                 std::string& error) {
    std::string course = normalizeCode(courseIn);
    std::string prerequisite = normalizeCode(prerequisiteIn);

    if (!courseByCode.contains(course)) {
        error = "Course " + course + " does not exist.";
        return false;
    }
    if (!courseByCode.contains(prerequisite)) {
        error = "Course " + prerequisite + " does not exist.";
        return false;
    }
    if (course == prerequisite) {
        error = "A course cannot be its own prerequisite.";
        return false;
    }
    if (graph.hasEdge(course, prerequisite)) {
        error = prerequisite + " is already a prerequisite of " + course + ".";
        return false;
    }

    // Cycle check (DFS): if the prerequisite already needs the course, directly
    // or through other courses, the new edge would close a loop and nobody
    // could ever take any course in it.
    SinglyLinkedList<int> path;
    if (graph.findPath(graph.indexOf(prerequisite), graph.indexOf(course), path)) {
        std::string loop = course + " needs " + prerequisite;
        for (auto* node = path.getHead()->next; node != nullptr; node = node->next) {
            loop += ", which needs " + graph.codeOf(node->data);
        }
        error = "Cannot add " + prerequisite + " as a prerequisite of " + course +
                ": it would create a loop (" + loop + ").";
        return false;
    }

    graph.addEdge(course, prerequisite);
    return true;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

int University::currentCredits(const Student& student) const {
    int total = 0;
    for (auto* node = student.enrolled.getHead(); node != nullptr; node = node->next) {
        Course* course = findCourse(node->data);
        if (course != nullptr) {
            total += course->credits;
        }
    }
    return total;
}
