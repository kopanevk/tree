#include "Tests.h"

namespace {
    using Tree = Test::IntTree;
    using Pair = Tree::ParentPair;
    using Test::CheckShape;
    using Test::MakeTree;

    void ReadUnorderedPairs() {
        auto tree = MakeTree({{{6, 60}, 4}, {{12, 120}, 8}, {{4, 40}, 8}, {{8, 80}, std::nullopt}});
        CHECK(tree.CheckInvariants() && tree.GetHeight() == 3 && tree.GetCount() == 4);
        CheckShape(tree, {{4, 1}, {6, 2}, {8, 0}, {12, 1}});
        CHECK(MakeTree({}).GetCount() == 0);
        auto single = MakeTree({{{-1, -1}, std::nullopt}});
        CHECK(single.Get(0).key == -1 && single.GetHeight() == 1);
    }

    void ImportDynamicArray() {
        auto pairs = Test::MakeArray<Pair>({
            {{6, 60}, 4}, {{12, 120}, 8}, {{8, 80}, std::nullopt}, {{4, 40}, 8}
        });
        auto tree = Tree::FromPairs(pairs);
        CHECK(tree.CheckInvariants());
        CheckShape(tree, {{4, 1}, {6, 2}, {8, 0}, {12, 1}});
        pairs[0].entry.value = 600;
        CHECK(*tree.Find(6) == 60);
    }

    void RejectBrokenPairs() {
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, std::nullopt}, {{1, 2}, 1}}));
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, std::nullopt}, {{2, 2}, std::nullopt}}));
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, 2}, {{2, 2}, 1}}));
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, std::nullopt}, {{2, 2}, 9}}));
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, std::nullopt}, {{2, 2}, 2}}));
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, std::nullopt}, {{2, 2}, 3}, {{3, 3}, 2}}));
        THROWS(std::invalid_argument, MakeTree({{{3, 3}, std::nullopt}, {{1, 1}, 3}, {{2, 2}, 3}}));
        THROWS(std::invalid_argument, MakeTree({
            {{8, 8}, std::nullopt}, {{4, 4}, 8}, {{12, 12}, 8}, {{10, 10}, 4}
        }));
        THROWS(std::invalid_argument, MakeTree({{{1, 1}, std::nullopt}, {{2, 2}, 1}, {{3, 3}, 2}}));

        DynamicArray<Pair> deep(10000);
        deep[0] = {{0, 0}, std::nullopt};
        for (int key = 1; key < deep.GetSize(); ++key)
            deep[key] = {{key, key}, key - 1};
        THROWS(std::invalid_argument, Tree::FromPairs(deep));
    }
}

void RunImportTests(Test::Runner& runner) {
    runner.Run("Импорт пар в произвольном порядке", ReadUnorderedPairs);
    runner.Run("Импорт ключей и значений из DynamicArray", ImportDynamicArray);
    runner.Run("Проверка связей, порядка и баланса при импорте", RejectBrokenPairs);
}
