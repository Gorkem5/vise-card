#include "check.hpp"

int main() {
    int ran = 0;
    for (auto& t : registry()) {
        int before = failures();
        try {
            t.fn();
        } catch (const std::exception& e) {
            std::cerr << "  EXCEPTION in " << t.name << ": " << e.what() << "\n";
            failures()++;
        }
        std::cout << (failures() == before ? "ok   " : "FAIL ") << t.name << "\n";
        ran++;
    }
    std::cout << ran << " tests, " << failures() << " failures\n";
    return failures() ? 1 : 0;
}
