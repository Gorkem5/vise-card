#pragma once

// tiny test harness, didn't want a dependency for this
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}

inline int& failures() {
    static int n = 0;
    return n;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, fn}); }
};

#define TEST(name)                                  \
    static void test_##name();                      \
    static Registrar reg_##name(#name, test_##name); \
    static void test_##name()

#define CHECK(cond)                                                                  \
    do {                                                                             \
        if (!(cond)) {                                                               \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << ": " #cond "\n"; \
            failures()++;                                                            \
        }                                                                            \
    } while (0)

#define CHECK_EQ(a, b)                                                                     \
    do {                                                                                   \
        auto&& va_ = (a);                                                                  \
        auto&& vb_ = (b);                                                                  \
        if (!(va_ == vb_)) {                                                               \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << ": " #a " == " #b "\n" \
                      << "    left:  " << va_ << "\n    right: " << vb_ << "\n";            \
            failures()++;                                                                  \
        }                                                                                  \
    } while (0)

#define CHECK_THROWS(expr)                                                              \
    do {                                                                                \
        bool threw_ = false;                                                            \
        try {                                                                           \
            expr;                                                                       \
        } catch (const std::exception&) {                                               \
            threw_ = true;                                                              \
        }                                                                               \
        if (!threw_) {                                                                  \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << ": no throw: " #expr "\n"; \
            failures()++;                                                               \
        }                                                                               \
    } while (0)

inline std::string read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open " + path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}
