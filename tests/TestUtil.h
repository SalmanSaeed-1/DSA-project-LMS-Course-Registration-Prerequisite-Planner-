#ifndef TEST_UTIL_H
#define TEST_UTIL_H

// Small helpers shared by all test files.

#include <iostream>
#include <string>

inline int testChecks = 0;
inline int testFailures = 0;

#define CHECK(condition)                                                    \
    do {                                                                    \
        testChecks++;                                                       \
        if (!(condition)) {                                                 \
            testFailures++;                                                 \
            std::cout << "  FAIL " << __FILE__ << ":" << __LINE__ << ": "   \
                      << #condition << "\n";                                \
        }                                                                   \
    } while (0)

inline std::string toText(int value) { return std::to_string(value); }
inline std::string toText(const std::string& value) { return value; }

// Walk linked nodes forward (next) and join their data with commas.
template <typename NodeT>
std::string walkForward(NodeT* node) {
    std::string out;
    for (; node != nullptr; node = node->next) {
        if (!out.empty()) out += ",";
        out += toText(node->data);
    }
    return out;
}

// Walk doubly linked nodes backward (prev).
template <typename NodeT>
std::string walkBackward(NodeT* node) {
    std::string out;
    for (; node != nullptr; node = node->prev) {
        if (!out.empty()) out += ",";
        out += toText(node->data);
    }
    return out;
}

// Test groups, one per test file.
void runLinearStructureTests();
void runLookupStructureTests();
void runGraphTests();
void runCoreTests();
void runRegistrationTests();
void runPlannerTests();
void runReportsTests();

#endif // TEST_UTIL_H
