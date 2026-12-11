// test_main.cpp - runs every registered TEST and prints a summary.
#include <exception>

#include "TestRunner.h"

int main() {
    int passed = 0;
    const int total = static_cast<int>(tr::registry().size());
    for (const tr::TestCase& t : tr::registry()) {
        tr::counters().failedChecksInTest = 0;
        try {
            t.fn();
        } catch (const std::exception& e) {
            tr::fail(__FILE__, __LINE__, std::string("unexpected exception: ") + e.what());
        }
        bool ok = tr::counters().failedChecksInTest == 0;
        if (ok) ++passed;
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << t.name << "\n";
    }
    std::cout << "\n" << passed << "/" << total << " tests passed (" << tr::counters().checks
              << " checks)\n";
    return passed == total ? 0 : 1;
}
