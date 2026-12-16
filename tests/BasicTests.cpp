#include "Tests.h"
#include <random>
#include <set>

namespace {
    using Tree = Test::IntTree;
    using Test::CheckKeys;
    using Test::MakeTree;

    void EmptyAndDuplicate() {
        Tree tree;
        CHECK(tree.GetCount() == 0);
        CHECK(tree.GetHeight() == 0 && tree.CheckInvariants());
        CHECK(tree.Find(10) == nullptr);
        CHECK(!tree.Contains(10) && !tree.Remove(10));
        THROWS(std::out_of_range, tree.Get(0));
        CHECK(tree.Insert(10, 99));
        CHECK(!tree.Insert(10, -5));
        CHECK(*tree.Find(10) == 99 && tree.GetCount() == 1);
        CHECK(tree.Get(0).key == 10 && tree.Get(0).value == 99);
        CHECK(tree.GetHeight() == 1 && tree.CheckInvariants());
        THROWS(std::out_of_range, tree.Get(1));
        CHECK(tree.Remove(10) && tree.GetCount() == 0 && tree.CheckInvariants());
    }

    void FourRotations() {
        using Test::MakeArray;
        const auto values = MakeArray<DynamicArray<int>>({
            MakeArray<int>({3, 2, 1}), MakeArray<int>({1, 2, 3}),
            MakeArray<int>({3, 1, 2}), MakeArray<int>({1, 3, 2})
        });
        for (int i = 0; i < values.GetSize(); ++i) {
            Tree tree;
            const auto& keys = values[i];
            for (int j = 0; j < keys.GetSize(); ++j) {
                CHECK(tree.Insert(keys[j], keys[j]));
                CHECK(tree.CheckInvariants());
            }
            CHECK(tree.GetHeight() == 2);
            CheckKeys(tree, {2, 1, 3}, TraversalOrder::KLP);
        }
    }

    void RemoveLeafAndOneChild() {
        auto tree = MakeTree({{{8, 8}, std::nullopt}, {{4, 4}, 8}, {{12, 12}, 8}, {{6, 6}, 4}});
        CHECK(tree.Remove(4));
        CheckKeys(tree, {8, 6, 12}, TraversalOrder::KLP);
        CHECK(!tree.Contains(4) && tree.CheckInvariants());
        CHECK(tree.Remove(12) && tree.CheckInvariants());
        CheckKeys(tree, {8, 6}, TraversalOrder::KLP);
    }

    void RemoveTwoChildren() {
        auto tree = MakeTree({
            {{5, 5}, std::nullopt}, {{3, 3}, 5}, {{8, 8}, 5}, {{7, 7}, 8},
            {{9, 9}, 8}
        });
        CHECK(tree.Remove(5) && tree.CheckInvariants());
        CheckKeys(tree, {7, 3, 8, 9}, TraversalOrder::KLP);
        CHECK(tree.GetCount() == 4 && tree.Get(2).key == 8);
    }

    void DeleteRebalances() {
        auto tree = MakeTree({
            {{5, 5}, std::nullopt}, {{2, 2}, 5}, {{8, 8}, 5}, {{7, 7}, 8},
            {{9, 9}, 8}
        });
        CHECK(tree.Remove(2) && tree.CheckInvariants());
        CheckKeys(tree, {8, 5, 7, 9}, TraversalOrder::KLP);

        tree = MakeTree({{{5, 5}, std::nullopt}, {{2, 2}, 5}, {{8, 8}, 5}, {{7, 7}, 8}});
        CHECK(tree.Remove(2) && tree.CheckInvariants());
        CheckKeys(tree, {7, 5, 8}, TraversalOrder::KLP);
    }

    void OrderedInput() {
        Tree tree;
        for (int i = 0; i < 4096; ++i)
            CHECK(tree.Insert(i, -i));
        CHECK(tree.GetHeight() <= 15 && tree.CheckInvariants());
        for (int i = 0; i < 4096; ++i)
            CHECK(tree.Get(static_cast<std::size_t>(i)).key == i);
        for (int i = 4095; i >= 0; --i)
            CHECK(tree.Remove(i));
        CHECK(tree.GetCount() == 0 && tree.CheckInvariants());
    }

    void RandomOperations() {
        Tree tree;
        std::set<int> expected;
        std::mt19937 random(42);
        std::uniform_int_distribution<int> key(-100, 100);
        for (int i = 0; i < 5000; ++i) {
            int value = key(random);
            switch (random() % 3) {
                case 0: CHECK(tree.Insert(value, -value) == expected.insert(value).second); break;
                case 1: CHECK(tree.Remove(value) == (expected.erase(value) == 1)); break;
                case 2: CHECK(tree.Contains(value) == (expected.count(value) == 1)); break;
            }
            CHECK(tree.GetCount() == expected.size() && tree.CheckInvariants());
        }

        std::size_t i = 0;
        for (int value : expected)
            CHECK(tree.Get(i++).key == value);
    }

    void CopyAndMove() {
        Tree source = MakeTree({{{2, 2}, std::nullopt}, {{1, 1}, 2}, {{3, 3}, 2}});
        Tree copy(source);
        CHECK(copy == source && copy.ContainsSubtree(source));
        CHECK(copy.Get(1).value == source.Get(1).value);
        CHECK(copy.Remove(1) && source.Contains(1));
        copy = source;
        CHECK(copy == source);
        const Tree& same = copy;
        copy = same;
        CHECK(copy == source && copy.CheckInvariants());
        Tree moved(std::move(copy));
        CHECK(moved == source && copy.GetCount() == 0);
        copy = std::move(moved);
        CHECK(copy == source && moved.GetCount() == 0);
    }

    void SuccessorKeepsRightChildAndValue() {
        auto tree = MakeTree({
            {{8, 80}, std::nullopt}, {{4, 40}, 8}, {{14, 140}, 8}, {{2, 20}, 4},
            {{6, 60}, 4}, {{10, 100}, 14}, {{16, 160}, 14}, {{11, 110}, 10}
        });
        CHECK(tree.Remove(8) && tree.CheckInvariants());
        CHECK(tree.GetCount() == 7 && !tree.Contains(8));
        CHECK(*tree.Find(10) == 100 && *tree.Find(11) == 110);
        CheckKeys(tree, {10, 4, 2, 6, 14, 11, 16}, TraversalOrder::KLP);
    }

}

void RunBasicTests(Test::Runner& runner) {
    runner.Run("Пустое дерево и дубликаты", EmptyAndDuplicate);
    runner.Run("Четыре случая AVL-поворотов", FourRotations);
    runner.Run("Удаление листа и узла с одним потомком", RemoveLeafAndOneChild);
    runner.Run("Удаление узла с двумя потомками", RemoveTwoChildren);
    runner.Run("Балансировка после удаления", DeleteRebalances);
    runner.Run("Упорядоченный ввод и массовое удаление", OrderedInput);
    runner.Run("Случайные операции против std::set", RandomOperations);
    runner.Run("Копирование, перемещение и владение", CopyAndMove);
    runner.Run("Сохранение значения и правого потомка преемника", SuccessorKeepsRightChildAndValue);
}
