#include "Tests.h"
#include "interfaces/ICollection.h"
#include <random>
#include <set>

namespace {
    using Tree = Test::IntTree;
    using Test::CheckShape;
    using Test::MakeTree;

    static_assert(!std::derived_from<Tree, ICollection<Tree::KeyValue>>);
    static_assert(std::same_as<decltype(&Tree::Insert), bool (Tree::*)(int, int)>);

    struct NoOrdering {};
    struct InvalidOrdering {
        void operator<(const InvalidOrdering&) const;
    };

    template <class K>
    concept ValidTreeKey = requires { typename AVLTree<K, int>; };

    static_assert(ValidTreeKey<int>);
    static_assert(!ValidTreeKey<NoOrdering>);
    static_assert(!ValidTreeKey<InvalidOrdering>);

    void EmptyTreeAndDuplicateKey() {
        Tree tree;
        CHECK(tree.GetCount() == 0);
        CHECK(tree.GetHeight() == 0);
        Test::CheckTree(tree);
        CHECK(tree.Find(10) == nullptr);
        CHECK(!tree.Contains(10) && !tree.Remove(10));
        CHECK(tree.GetCount() == 0);
        CHECK(tree.Insert(10, 99));
        CHECK(!tree.Insert(10, -5));
        CHECK(*tree.Find(10) == 99 && tree.GetCount() == 1);
        CHECK(!tree.Remove(11) && tree.GetCount() == 1);
        CHECK(tree.GetHeight() == 1);
        Test::CheckTree(tree);
        CHECK(tree.Remove(10) && tree.GetCount() == 0);
        Test::CheckTree(tree);
    }

    void InsertTriggersAllFourRotations() {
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
                Test::CheckTree(tree);
            }
            CHECK(tree.GetHeight() == 2);
            CheckShape(tree, {{1, 1}, {2, 0}, {3, 1}});
        }
    }

    void RemoveLeafAndNodeWithOneChild() {
        auto tree = MakeTree({{8, 8}, {4, 4}, {12, 12}, {6, 6}});
        CHECK(tree.Remove(4));
        CheckShape(tree, {{6, 1}, {8, 0}, {12, 1}});
        CHECK(!tree.Contains(4));
        Test::CheckTree(tree);
        CHECK(tree.Remove(12));
        Test::CheckTree(tree);
        CheckShape(tree, {{6, 1}, {8, 0}});
    }

    void RemoveRootWithTwoChildren() {
        auto tree = MakeTree({{5, 5}, {3, 3}, {8, 8}, {7, 7}, {9, 9}});
        CHECK(tree.Remove(5));
        Test::CheckTree(tree);
        CheckShape(tree, {{3, 1}, {7, 0}, {8, 1}, {9, 2}});
        CHECK(tree.GetCount() == 4 && tree.Contains(8));
    }

    void RemoveTriggersSingleAndDoubleRotations() {
        auto tree = MakeTree({{5, 5}, {2, 2}, {8, 8}, {7, 7}, {9, 9}});
        CHECK(tree.Remove(2));
        Test::CheckTree(tree);
        CheckShape(tree, {{5, 1}, {7, 2}, {8, 0}, {9, 1}});

        tree = MakeTree({{5, 5}, {2, 2}, {8, 8}, {7, 7}});
        CHECK(tree.Remove(2));
        Test::CheckTree(tree);
        CheckShape(tree, {{5, 1}, {7, 0}, {8, 1}});
    }

    void InsertAscendingAndRemoveDescending() {
        Tree tree;
        for (int i = 0; i < 4096; ++i)
            CHECK(tree.Insert(i, -i));
        CHECK(tree.GetHeight() <= 15);
        Test::CheckTree(tree);
        CHECK(tree.GetCount() == 4096);
        int next = 0;
        tree.ForEach([&](const Tree::KeyValue& entry) {
            CHECK(entry.key == next && entry.value == -next);
            ++next;
        });
        CHECK(next == 4096);
        for (int i = 4095; i >= 0; --i)
            CHECK(tree.Remove(i));
        CHECK(tree.GetCount() == 0);
        Test::CheckTree(tree);
    }

    void CompareRandomOperationsWithStdSet() {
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
            CHECK(tree.GetCount() == expected.size());
            Test::CheckTree(tree);
        }

        auto it = expected.begin();
        tree.ForEach([&](const Tree::KeyValue& entry) {
            CHECK(it != expected.end() && entry.key == *it);
            ++it;
        });
        CHECK(it == expected.end());
    }

    void CopyIndependenceAndMoveOwnership() {
        Tree source = MakeTree({{2, 2}, {1, 1}, {3, 3}});
        Tree copy(source);
        CHECK(copy == source && copy.ContainsSubtree(source));
        CHECK(copy.GetCount() == 3 && *copy.Find(2) == *source.Find(2));
        CHECK(copy.Remove(1) && source.Contains(1));
        copy = source;
        CHECK(copy == source);
        const Tree& same = copy;
        copy = same;
        CHECK(copy == source);
        Test::CheckTree(copy);
        Tree moved(std::move(copy));
        CHECK(moved == source && copy.GetCount() == 0);
        Test::CheckTree(copy);
        CHECK(copy.Insert(9, 9));
        copy = std::move(moved);
        CHECK(copy == source && copy.GetCount() == 3);
        Test::CheckTree(copy);
        CHECK(moved.GetCount() == 0);
        Test::CheckTree(moved);
        copy = Tree();
        CHECK(copy.GetCount() == 0);
        Test::CheckTree(copy);
    }

    void RemovePreservesSuccessorAndRightChild() {
        auto tree = MakeTree({
            {8, 80}, {4, 40}, {14, 140}, {2, 20},
            {6, 60}, {10, 100}, {16, 160}, {11, 110}
        });
        CHECK(tree.Remove(8));
        Test::CheckTree(tree);
        CHECK(tree.GetCount() == 7 && !tree.Contains(8));
        CHECK(*tree.Find(10) == 100 && *tree.Find(11) == 110);
        CheckShape(tree, {{2, 2}, {4, 1}, {6, 2}, {10, 0}, {11, 2}, {14, 1}, {16, 2}});
    }

}

void RunAVLTreeCoreTests(Test::Runner& runner) {
    std::cout << "\n" << __FILE__ << " — Вставка, удаление и балансировка\n";
    runner.Run("Insert и Remove — пустое дерево и повторный ключ", EmptyTreeAndDuplicateKey);
    runner.Run("Insert — повороты LL, RR, LR и RL", InsertTriggersAllFourRotations);
    runner.Run("Remove — лист и узел с одним ребёнком", RemoveLeafAndNodeWithOneChild);
    runner.Run("Remove — корень с двумя детьми", RemoveRootWithTwoChildren);
    runner.Run("Remove — одиночный и двойной повороты", RemoveTriggersSingleAndDoubleRotations);
    runner.Run("Insert и Remove — 4096 ключей по порядку и удаление в обратном порядке", InsertAscendingAndRemoveDescending);
    runner.Run("Insert, Remove и Contains — 5000 случайных операций со сверкой по std::set", CompareRandomOperationsWithStdSet);
    runner.Run("Копирование и перемещение — независимость копии и состояние исходного дерева", CopyIndependenceAndMoveOwnership);
    runner.Run("Remove — сохранение значения преемника и его правого ребёнка", RemovePreservesSuccessorAndRightChild);
}
