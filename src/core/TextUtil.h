#ifndef TEXT_UTIL_H
#define TEXT_UTIL_H

// Small text helpers used for input checking and the data files.

#include <string>

// Remove spaces, tabs and line-ending characters from both ends.
std::string trim(const std::string& text);

std::string toUpper(const std::string& text);
std::string toLower(const std::string& text);

// Parse a whole string as an int ("12" ok, "12a" or "" not). Returns false on failure.
bool parseInt(const std::string& text, int& out);

// Split line at every separator into the fields array. Returns how many fields
// the line has; only the first maxFields of them are stored.
int splitLine(const std::string& line, char separator, std::string fields[], int maxFields);

// True if the text can be stored in a data file field (no '|' or line breaks).
bool isValidField(const std::string& text);

// Course code: letters followed by digits, e.g. CS101 (already upper case).
bool isValidCourseCode(const std::string& code);

// Registration number: 4 to 12 digits.
bool isValidRegNo(const std::string& regNo);

// Username: starts with a letter, then letters, digits, '.' or '_' (lower case).
bool isValidUsername(const std::string& username);

#endif // TEXT_UTIL_H
