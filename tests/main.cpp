#include "Tests.h"

static int total = 0;
static int failed = 0;

void check(const char* name, bool passed, const char* expression, const char* file, int line) {
    ++total;
    if (passed) {
        std::cout << "  [PASS] " << name << '\n';
    } else {
        ++failed;
        std::cout << "  [FAIL] " << name << '\n'
                  << "         " << file << ':' << line << " — " << expression << '\n';
    }
}

int main() {
    try {
        test_AVLTree();
        test_Set();
        test_DynamicArray();
    } catch (const std::exception& error) {
        std::cerr << "Непредвиденное исключение: " << error.what() << '\n';
        return 1;
    }

    std::cout << "\nПройдено: " << total - failed << '/' << total << ", ошибок: " << failed << '\n';
    return failed == 0 ? 0 : 1;
}
