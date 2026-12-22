#include "Tests.h"
#include "set/Set.h"
#include <memory>
#include <string>

namespace {
    using Test::MakeArray;

    void SetThroughCollection() {
        Set<int> values;
        ICollection<int>& collection = values;
        CHECK(collection.Insert(4));
        CHECK(!collection.Insert(4));
        CHECK(collection.Contains(4) && collection.GetCount() == 1);
        CHECK(collection.Remove(4));
        CHECK(!collection.Remove(4));
        CHECK(!values.Contains(4) && values.GetCount() == 0);
    }

    void BasicOperations() {
        const auto input = MakeArray<std::string>({"яблоко", "груша", "яблоко"});
        Set<std::string> values(input);
        CHECK(values.GetCount() == 2);
        CHECK(!values.Insert("яблоко"));
        CHECK(values.Insert("слива"));
        CHECK(values.Contains("слива"));
        CHECK(values.Remove("груша") && !values.Remove("груша"));
        CHECK(!values.Contains("груша") && values.GetCount() == 2);
        CHECK(input.GetSize() == 3 && input[1] == "груша");

        auto copy = values;
        CHECK(copy == values && copy.Remove("яблоко"));
        CHECK(copy != values && values.Contains("яблоко"));
    }

    void SetAlgebra() {
        const Set<int> first(MakeArray<int>({4, 1, 2}));
        const Set<int> second(MakeArray<int>({5, 2, 4}));
        const Set<int> shared(MakeArray<int>({2, 4}));
        const Set<int> empty{DynamicArray<int>()};

        CHECK(first.Union(second) == Set<int>(MakeArray<int>({1, 2, 4, 5})));
        CHECK(first.Union(second) == second.Union(first));
        CHECK(first.Intersection(second) == shared);
        CHECK(first.Difference(second) == Set<int>(MakeArray<int>({1})));
        CHECK(second.Difference(first) == Set<int>(MakeArray<int>({5})));
        CHECK(shared.IsSubsetOf(first) && shared.IsSubsetOf(second));
        CHECK(!first.IsSubsetOf(second) && !second.IsSubsetOf(first));
        CHECK(empty.IsSubsetOf(first) && !first.IsSubsetOf(empty));
        CHECK(first.IsSubsetOf(first) && first.Difference(first) == empty);
        CHECK(first.Intersection(empty) == empty && first.Union(empty) == first);
        CHECK(first == Set<int>(MakeArray<int>({2, 1, 4})));
    }

    struct ByKey {
        int key;
        std::string label;

        bool operator<(const ByKey& other) const { return key < other.key; }
    };

    void EquivalenceByOrdering() {
        Set<ByKey> left(MakeArray<ByKey>({{7, "первый"}}));
        Set<ByKey> right(MakeArray<ByKey>({{7, "второй"}}));
        CHECK(!left.Insert({7, "дубликат"}));
        CHECK(left.Contains({7, ""}) && left == right && left.IsSubsetOf(right));
        auto merged = left.Union(right);
        CHECK(merged.GetCount() == 1);
        merged.ForEach([](const ByKey& value) { CHECK(value.label == "первый"); });
    }

    void FunctionalOperations() {
        const Set<int> values(MakeArray<int>({3, 1, 2}));
        auto mapped = values.Map([](int value) { return std::to_string(value % 2); });
        CHECK(mapped == Set<std::string>(MakeArray<std::string>({"0", "1"})));
        CHECK(values.Where([](int value) { return value > 1; }) == Set<int>(MakeArray<int>({2, 3})));
        CHECK(values.Where([](int) { return false; }).GetCount() == 0);

        auto digits = values.Reduce([](int value, std::unique_ptr<int> total) {
            *total = 10 * *total + value;
            return total;
        }, std::make_unique<int>(0));
        CHECK(*digits == 123);
        CHECK(Set<int>().Reduce([](int value, int total) { return value + total; }, 7) == 7);
    }
}

void RunSetTests(Test::Runner& runner) {
    runner.Run("Вставка и удаление в множестве через ICollection", SetThroughCollection);
    runner.Run("Вставка, поиск и удаление в множестве", BasicOperations);
    runner.Run("Объединение, пересечение, разность и включение", SetAlgebra);
    runner.Run("Эквивалентность элементов множества по порядку", EquivalenceByOrdering);
    runner.Run("Map, Where и Reduce множества", FunctionalOperations);
}
