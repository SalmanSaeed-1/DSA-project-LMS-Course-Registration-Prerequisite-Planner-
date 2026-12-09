// Console test runner. Run: lms_tests (or ctest).

#include <iostream>

#include "TestUtil.h"

int main() {
    runLinearStructureTests();
    runLookupStructureTests();
    runGraphTests();
    runCoreTests();
    runRegistrationTests();
    runPlannerTests();
    runReportsTests();

    std::cout << "\n" << (testChecks - testFailures) << "/" << testChecks
              << " checks passed\n";
    return testFailures == 0 ? 0 : 1;
}
