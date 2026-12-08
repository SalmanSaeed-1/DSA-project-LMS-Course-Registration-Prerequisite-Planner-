#include "core/Grades.h"

const GradeInfo GRADE_TABLE[] = {
    {"A", 4.00},  {"A-", 3.67}, {"B+", 3.33}, {"B", 3.00},
    {"B-", 2.67}, {"C+", 2.33}, {"C", 2.00},  {"C-", 1.67},
    {"D+", 1.33}, {"D", 1.00},  {"F", 0.00},
};

const int GRADE_COUNT = sizeof(GRADE_TABLE) / sizeof(GRADE_TABLE[0]);

double gradePoints(const std::string& grade) {
    for (int i = 0; i < GRADE_COUNT; i++) {   // linear search
        if (grade == GRADE_TABLE[i].letter) {
            return GRADE_TABLE[i].points;
        }
    }
    return -1.0;
}

bool isValidGrade(const std::string& grade) {
    return gradePoints(grade) >= 0.0;
}

bool isPassingGrade(const std::string& grade) {
    return isValidGrade(grade) && grade != "F";
}
