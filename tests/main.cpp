#include "Tests.h"

void Test::Check(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        throw std::runtime_error(std::string(file) + ':' + std::to_string(line) +
                                 " — " + expression);
    }
}

Test::IntTree Test::MakeTree(std::initializer_list<IntTree::Entry> entries) {
    IntTree tree;
    for (const auto& entry : entries)
        CHECK(tree.Insert(entry));
    return tree;
}

void Test::CheckKeys(const IntTree& tree, std::initializer_list<int> expected) {
    auto enumerator = tree.GetEnumerator();
    for (int key : expected) {
        CHECK(enumerator->MoveNext());
        CHECK(enumerator->GetCurrent().key == key);
    }
    CHECK(!enumerator->MoveNext());
}

void Test::CheckShape(const IntTree& tree, std::initializer_list<KeyAtDepth> expected) {
    auto item = expected.begin();
    tree.ForEach([&](const IntTree::Entry& entry, int depth) {
        CHECK(item != expected.end());
        CHECK(entry.key == item->key && depth == item->depth);
        ++item;
    });
    CHECK(item == expected.end());
}

void Test::Runner::Run(const char* name, void (*test)()) {
    try {
        test();
        ++passed_;
        std::cout << "OK  " << name << '\n';
    } catch (const std::exception& error) {
        ++failed_;
        std::cerr << "FAIL  " << name << ": " << error.what() << '\n';
    } catch (...) {
        ++failed_;
        std::cerr << "FAIL  " << name << ": неизвестное исключение\n";
    }
}

int Test::Runner::Report() const {
    std::cout << "Пройдено: " << passed_ << ", ошибок: " << failed_ << '\n';
    return failed_ == 0 ? 0 : 1;
}

int main() {
    Test::Runner runner;
    RunBasicTests(runner);
    RunOperationTests(runner);
    RunSetTests(runner);
    return runner.Report();
}
