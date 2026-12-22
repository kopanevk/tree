#include <vector>

namespace Test {
    template <class K, class V>
    void CheckTree(const AVLTree<K, V>& tree) {
        std::vector<int> depths;
        const K* previous = nullptr;
        tree.ForEach([&](const auto& entry, int depth) {
            CHECK(!previous || *previous < entry.key);
            previous = std::addressof(entry.key);
            depths.push_back(depth);
        });
        CHECK(depths.size() == tree.GetCount());
        CHECK(CheckBalance(depths, 0) == tree.GetHeight());
    }

    template <class T>
    DynamicArray<T> MakeArray(std::initializer_list<T> items) {
        return DynamicArray<T>(items.begin(), static_cast<int>(items.size()));
    }

    template <class Exception, class Action>
    void Throws(Action action, const char* expression, const char* file, int line) {
        try {
            action();
        } catch (const Exception& error) {
            Check(typeid(error) == typeid(Exception), expression, file, line);
            return;
        }
        Check(false, expression, file, line);
    }
}
