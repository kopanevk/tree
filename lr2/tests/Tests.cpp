#include "Tests.h"
#include <sstream>

static int total = 0;
static int failed = 0;
static std::ostringstream report;

void suite(const char* name) {
    report << "\n=== " << name << " ===\n";
}

void check(const char* name, bool passed, const char* expression, const char* file, int line) {
    ++total;
    if (passed) {
        report << "  [PASS] " << name << '\n';
    } else {
        ++failed;
        report << "  [FAIL] " << name << '\n'
               << "         " << file << ':' << line << " — " << expression << '\n';
    }
}

int runTests(std::ostream& output) {
    total = 0;
    failed = 0;
    report.str("");
    report.clear();
    try {
        test_TextLayout();
        test_WordPageIndex();
        test_Library();
        test_Dictionary();
        test_HashTable();
    } catch (const std::exception& error) {
        output << report.view() << "Непредвиденное исключение: " << error.what() << '\n';
        return 1;
    }

    output << report.view() << "\nПройдено: " << total - failed << '/' << total
           << ", ошибок: " << failed << '\n';
    return failed == 0 ? 0 : 1;
}
