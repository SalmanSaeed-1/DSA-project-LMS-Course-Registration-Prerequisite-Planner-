#ifndef USER_H
#define USER_H

// Faculty and admin accounts. Students are stored separately (Student.h)
// because they log in with a registration number instead of a username.
// Everyone also needs their password to log in.

#include <string>

#include "ds/SinglyLinkedList.h"

enum class Role { Student, Faculty, Admin };

struct User {
    std::string username;       // lower case, used to log in
    std::string name;
    std::string passwordHash;   // see Password.h; empty = cannot log in yet
    Role role = Role::Faculty;

    // Faculty only: codes of the courses this teacher teaches.
    SinglyLinkedList<std::string> courses;
};

#endif // USER_H
