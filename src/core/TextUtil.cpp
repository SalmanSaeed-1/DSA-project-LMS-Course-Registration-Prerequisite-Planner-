#include "core/TextUtil.h"

static bool isSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool isDigit(char c) { return c >= '0' && c <= '9'; }
static bool isUpperLetter(char c) { return c >= 'A' && c <= 'Z'; }
static bool isLowerLetter(char c) { return c >= 'a' && c <= 'z'; }

std::string trim(const std::string& text) {
    int start = 0;
    int end = static_cast<int>(text.size()) - 1;
    while (start <= end && isSpace(text[start])) start++;
    while (end >= start && isSpace(text[end])) end--;
    return text.substr(start, end - start + 1);
}

std::string toUpper(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        if (isLowerLetter(c)) c = static_cast<char>(c - 'a' + 'A');
    }
    return result;
}

std::string toLower(const std::string& text) {
    std::string result = text;
    for (char& c : result) {
        if (isUpperLetter(c)) c = static_cast<char>(c - 'A' + 'a');
    }
    return result;
}

bool parseInt(const std::string& text, int& out) {
    if (text.empty() || text.size() > 9) {   // 9 digits always fit in an int
        return false;
    }
    int start = (text[0] == '-') ? 1 : 0;
    if (start == 1 && text.size() == 1) {
        return false;
    }
    int value = 0;
    for (size_t i = start; i < text.size(); i++) {
        if (!isDigit(text[i])) return false;
        value = value * 10 + (text[i] - '0');
    }
    out = (start == 1) ? -value : value;
    return true;
}

int splitLine(const std::string& line, char separator, std::string fields[], int maxFields) {
    int count = 0;
    std::string current;
    for (char c : line) {
        if (c == separator) {
            if (count < maxFields) fields[count] = current;
            count++;
            current.clear();
        } else {
            current += c;
        }
    }
    if (count < maxFields) fields[count] = current;
    return count + 1;
}

bool isValidField(const std::string& text) {
    for (char c : text) {
        if (c == '|' || c == '\n' || c == '\r') return false;
    }
    return true;
}

bool isValidCourseCode(const std::string& code) {
    if (code.empty() || code.size() > 10) return false;
    size_t i = 0;
    while (i < code.size() && isUpperLetter(code[i])) i++;
    if (i == 0 || i == code.size()) return false;   // needs letters, then digits
    while (i < code.size() && isDigit(code[i])) i++;
    return i == code.size();
}

bool isValidRegNo(const std::string& regNo) {
    if (regNo.size() < 4 || regNo.size() > 12) return false;
    for (char c : regNo) {
        if (!isDigit(c)) return false;
    }
    return true;
}

bool isValidUsername(const std::string& username) {
    if (username.empty() || username.size() > 30 || !isLowerLetter(username[0])) {
        return false;
    }
    for (char c : username) {
        if (!isLowerLetter(c) && !isDigit(c) && c != '.' && c != '_') return false;
    }
    return true;
}
