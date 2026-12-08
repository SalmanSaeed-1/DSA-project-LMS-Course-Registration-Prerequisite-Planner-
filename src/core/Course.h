#ifndef COURSE_H
#define COURSE_H

// A course section in the catalogue.

#include <string>

#include "ds/DoublyLinkedList.h"
#include "ds/LinkedQueue.h"

struct Course {
    std::string code;      // e.g. CS214 (upper case)
    std::string title;
    int credits = 0;
    int capacity = 0;      // number of seats
    std::string teacher;   // faculty username

    // Registration numbers of enrolled students, in registration order.
    // Forward walk = registration order, backward walk = latest first.
    DoublyLinkedList<std::string> roster;

    // Registration numbers of students waiting for a seat, first in line first.
    LinkedQueue<std::string> waitlist;

    int seatsTaken() const { return roster.size(); }
    int seatsFree() const { return capacity > roster.size() ? capacity - roster.size() : 0; }
    bool isFull() const { return roster.size() >= capacity; }

    // Department = the letters at the start of the code ("AI201" -> "AI").
    std::string department() const {
        size_t i = 0;
        while (i < code.size() && code[i] >= 'A' && code[i] <= 'Z') i++;
        return code.substr(0, i);
    }
};

#endif // COURSE_H
