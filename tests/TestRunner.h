// TestRunner.h - a tiny self-made test framework (no third-party library).
//
//   TEST(name) { CHECK(cond); CHECK_EQ(actual, expected); CHECK_THROWS(expr, Type); }
//
// Each TEST registers itself before main() runs; test_main.cpp runs them all
// and prints PASS/FAIL per test plus totals. A failed CHECK prints the file,
// line and expression but lets the test continue.
// (std::vector is used here only for the runner's own bookkeeping.)
#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace tr {

struct TestCase {
    const char* name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

struct Counters {
    int checks = 0;
    int failedChecksInTest = 0;
};

inline Counters& counters() {
    static Counters c;
    return c;
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) { registry().push_back(TestCase{name, fn}); }
};

inline void fail(const char* file, int line, const std::string& what) {
    ++counters().failedChecksInTest;
    std::cout << "    check failed at " << file << ":" << line << ": " << what << "\n";
}

}  // namespace tr

#define TEST(name)                                         \
    static void name();                                    \
    static const tr::Registrar name##_registrar(#name, name); \
    static void name()

#define CHECK(cond)                                         \
    do {                                                    \
        ++tr::counters().checks;                            \
        if (!(cond)) tr::fail(__FILE__, __LINE__, #cond);   \
    } while (0)

#define CHECK_EQ(actual, expected)                                                   \
    do {                                                                             \
        ++tr::counters().checks;                                                     \
        const auto& a_ = (actual);                                                   \
        const auto& e_ = (expected);                                                 \
        if (!(a_ == e_)) {                                                           \
            std::ostringstream os_;                                                  \
            os_ << #actual << " == " << #expected << "\n      got:      " << a_      \
                << "\n      expected: " << e_;                                       \
            tr::fail(__FILE__, __LINE__, os_.str());                                 \
        }                                                                            \
    } while (0)

#define CHECK_THROWS(expr, ExceptionType)                                            \
    do {                                                                             \
        ++tr::counters().checks;                                                     \
        bool thrown_ = false;                                                        \
        try {                                                                        \
            (void)(expr);                                                            \
        } catch (const ExceptionType&) {                                             \
            thrown_ = true;                                                          \
        }                                                                            \
        if (!thrown_) tr::fail(__FILE__, __LINE__, #expr " did not throw " #ExceptionType); \
    } while (0)
