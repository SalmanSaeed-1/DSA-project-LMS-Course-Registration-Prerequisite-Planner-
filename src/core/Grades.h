#ifndef GRADES_H
#define GRADES_H

// Letter grades and their grade points (4.0 scale).
// The grade table is a plain array, searched with linear search.

#include <string>

struct GradeInfo {
    const char* letter;
    double points;
};

extern const GradeInfo GRADE_TABLE[];
extern const int GRADE_COUNT;

// Grade points for a letter grade, or -1 if it is not a valid grade. O(n)
double gradePoints(const std::string& grade);

bool isValidGrade(const std::string& grade);

// Every valid grade except F is a pass.
bool isPassingGrade(const std::string& grade);

#endif // GRADES_H
