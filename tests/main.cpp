#include "Tests.h"
#include <algorithm>
#include <cstdlib>

void Test::Check(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        throw std::runtime_error(std::string(file) + ':' + std::to_string(line) +
                                 " — " + expression);
    }
}

Test::IntTree Test::MakeTree(std::initializer_list<IntTree::KeyValue> entries) {
    IntTree tree;
    for (const auto& entry : entries)
        CHECK(tree.Insert(entry.key, entry.value));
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
    tree.ForEach([&](const IntTree::KeyValue& entry, int depth) {
        CHECK(item != expected.end());
        CHECK(entry.key == item->key && depth == item->depth);
        ++item;
    });
    CHECK(item == expected.end());
}

int Test::CheckBalance(std::span<const int> depths, int depth) {
    if (depths.empty())
        return 0;
    // В ЛКП корень ветви имеет наименьшую глубину и разделяет левую и правую части.
    auto root = std::min_element(depths.begin(), depths.end());
    CHECK(*root == depth);
    auto index = root - depths.begin();
    int left = CheckBalance(depths.first(index), depth + 1);
    int right = CheckBalance(depths.subspan(index + 1), depth + 1);
    CHECK(std::abs(left - right) <= 1);
    return 1 + std::max(left, right);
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
    RunAVLTreeCoreTests(runner);
    RunAVLTreeOperationsTests(runner);
    RunSetTests(runner);
    return runner.Report();
}
