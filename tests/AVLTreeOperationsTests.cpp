#include "Tests.h"
#include <memory>
#include <string>

namespace {
    using Tree = Test::IntTree;
    using Test::CheckKeys;
    using Test::MakeTree;

    void ForEachVisitsKeysInAscendingOrder() {
        auto tree = MakeTree({{8, 80}, {4, 40}, {12, 120},
                              {6, 60}, {10, 100}});
        CheckKeys(tree, {4, 6, 8, 10, 12});
        std::string keys;
        tree.ForEach([&](const Tree::Entry& item) {
            keys += std::to_string(item.key) + " ";
            CHECK(item.value == item.key * 10);
        });
        CHECK(keys == "4 6 8 10 12 ");
        Tree empty;
        empty.ForEach([](const Tree::Entry&) { CHECK(false); });
    }

    void EnumeratorResetAndBoundaryAccess() {
        auto tree = MakeTree({{2, 200}, {1, 1}, {3, 3}});
        const ICollection<Tree::Entry, int>& collection = tree;
        CHECK(collection.GetCount() == 3 && collection.Contains(3));
        CHECK(!collection.Contains(4));

        const IEnumerable<Tree::Entry>& enumerable = tree;
        auto iterator = enumerable.GetEnumerator();
        THROWS(std::out_of_range, iterator->GetCurrent());
        CHECK(iterator->MoveNext() && iterator->GetCurrent().key == 1);
        CHECK(iterator->MoveNext() && iterator->GetCurrent().key == 2);
        iterator->Reset();
        THROWS(std::out_of_range, iterator->GetCurrent());
        CHECK(iterator->MoveNext() && iterator->GetCurrent().key == 1);
        CHECK(iterator->MoveNext() && iterator->GetCurrent().key == 2);
        CHECK(iterator->MoveNext() && iterator->GetCurrent().key == 3);
        CHECK(!iterator->MoveNext() && !iterator->MoveNext());
        THROWS(std::out_of_range, iterator->GetCurrent());

        Tree empty;
        auto end = empty.GetEnumerator();
        CHECK(!end->MoveNext());
        end->Reset();
        THROWS(std::out_of_range, end->GetCurrent());
    }

    void MapKeyCollisionsWhereAndReduceOrder() {
        auto tree = MakeTree({{2, 20}, {1, 10}, {3, 30}});
        auto mapped = tree.Map([](const Tree::Entry& entry) {
            return Tree::Entry{entry.key % 2, -entry.value};
        });
        CheckKeys(mapped, {0, 1});
        Test::CheckTree(mapped);
        CHECK(*mapped.Find(0) == -20 && *mapped.Find(1) == -10);

        auto filtered = tree.Where([](const Tree::Entry& entry) { return entry.value >= 20; });
        CheckKeys(filtered, {2, 3});
        Test::CheckTree(filtered);
        CHECK(*filtered.Find(3) == 30);

        auto joined = tree.Reduce([](const Tree::Entry& entry, std::string text) {
            return text + std::to_string(entry.value);
        }, std::string{});
        CHECK(joined == "102030");

        auto combine = [](const Tree::Entry& entry, int accumulator) {
            return 2 * entry.key + 3 * accumulator;
        };
        CHECK(tree.Reduce(combine, 4) == 144);
        CHECK(Tree().Reduce(combine, 20) == 20);
        CheckKeys(tree, {1, 2, 3});
        THROWS(std::runtime_error, tree.Map([](const Tree::Entry&) -> Tree::Entry {
            throw std::runtime_error("callback");
        }));
        CHECK(tree.GetCount() == 3);
        Test::CheckTree(tree);
    }

    void GetSubtreeCopyAndContainsSubtreeShape() {
        auto tree = MakeTree({{8, 8}, {4, 4}, {12, 12}, {6, 6}});
        auto branch = tree.GetSubtree(4);
        CHECK(branch.GetCount() == 2);
        Test::CheckTree(branch);
        Test::CheckShape(branch, {{4, 0}, {6, 1}});
        CHECK(tree.ContainsSubtree(branch));
        CHECK(tree.ContainsSubtree(tree) && tree.ContainsSubtree(Tree()));
        CHECK(!Tree().ContainsSubtree(tree));
        CHECK(!tree.ContainsSubtree(MakeTree({{6, 6}, {4, 4}})));
        CHECK(!tree.ContainsSubtree(MakeTree({{4, 4}})));
        CHECK(tree.GetSubtree(12).GetCount() == 1);
        THROWS(std::out_of_range, tree.GetSubtree(99));

        CHECK(branch.Remove(6) && branch.Insert(5, 50));
        CHECK(branch.GetCount() == 2 && tree.GetCount() == 4);
        CHECK(tree.Contains(6) && !tree.Contains(5));
        Test::CheckTree(tree);
    }

    void CompareKeysAndMergeKeepingLeftValue() {
        auto left = MakeTree({{1, 1}, {2, 2}});
        auto same = MakeTree({{2, 20}, {1, 10}});
        auto other = MakeTree({{2, 20}, {3, 30}});
        CHECK(left == same && !(left != same));
        CHECK(left != other && left != Tree());
        auto merged = left + other;
        CheckKeys(merged, {1, 2, 3});
        Test::CheckTree(merged);
        CHECK(*merged.Find(2) == 2 && *merged.Find(3) == 30);
        CHECK(left.GetCount() == 2 && other.GetCount() == 2);
    }

    void FindStringValuesByIntegerKey() {
        using Catalog = AVLTree<int, std::string>;
        Catalog catalog;
        CHECK(catalog.Insert(10, "Ирина"));
        CHECK(catalog.Insert(5, "Андрей"));
        CHECK(catalog.GetCount() == 2);
        Test::CheckTree(catalog);
        CHECK(catalog.Find(5) && *catalog.Find(5) == "Андрей");
        CHECK(*catalog.Find(10) == "Ирина");
        CHECK(!catalog.Insert(10, "Другое имя"));
        CHECK(catalog.Remove(10) && catalog.GetCount() == 1);
    }

    struct NonAssignable {
        explicit NonAssignable(int number) : value(number) {}
        NonAssignable(const NonAssignable&) = default;
        NonAssignable& operator=(const NonAssignable&) = delete;

        int value;
    };

    void RemoveWithoutValueAssignment() {
        AVLTree<int, NonAssignable> tree;
        CHECK(tree.Insert(2, NonAssignable(20)));
        CHECK(tree.Insert(1, NonAssignable(10)));
        CHECK(tree.Insert(3, NonAssignable(30)));
        CHECK(tree.Remove(2));
        CHECK(tree.Find(3) && tree.Find(3)->value == 30);
        Test::CheckTree(tree);
    }

    void ReduceWithMoveOnlyValueAndAccumulator() {
        AVLTree<std::string, std::unique_ptr<int>> tree;
        CHECK(tree.Insert("b", std::make_unique<int>(20)));
        CHECK(tree.Insert("a", std::make_unique<int>(10)));
        CHECK(tree.Insert("c", std::make_unique<int>(30)));
        CHECK(tree.Remove("b"));
        Test::CheckTree(tree);
        CHECK(**tree.Find("c") == 30);
        auto sum = tree.Reduce([](const auto& entry, std::unique_ptr<int> result) {
            *result += *entry.value;
            return result;
        }, std::make_unique<int>(0));
        CHECK(*sum == 40);
    }

    void InsertAndRemoveTreeEntriesViaICollection() {
        Tree tree;
        ICollection<Tree::Entry, int>& collection = tree;
        CHECK(collection.Insert({4, 40}));
        CHECK(!collection.Insert({4, 99}));
        CHECK(collection.Contains(4) && collection.GetCount() == 1);
        CHECK(tree.Find(4) && *tree.Find(4) == 40);
        CHECK(collection.Remove(4));
        CHECK(!collection.Remove(4));
        CHECK(collection.GetCount() == 0);
        Test::CheckTree(tree);
    }

}

void RunAVLTreeOperationsTests(Test::Runner& runner) {
    std::cout << "\n" << __FILE__ << " — Обход, обработка записей и поддеревья\n";
    runner.Run("ForEach — обход ЛКП по возрастанию ключей", ForEachVisitsKeysInAscendingOrder);
    runner.Run("TreeEnumerator — Reset и GetCurrent до начала и после конца обхода", EnumeratorResetAndBoundaryAccess);
    runner.Run("ICollection — вставка записи и удаление по ключу", InsertAndRemoveTreeEntriesViaICollection);
    runner.Run("Map, Where и Reduce — совпадение ключей, отбор и порядок свёртки", MapKeyCollisionsWhereAndReduceOrder);
    runner.Run("GetSubtree и ContainsSubtree — независимость копии и совпадение формы", GetSubtreeCopyAndContainsSubtreeShape);
    runner.Run("Операторы == и + — сравнение ключей и приоритет значения слева", CompareKeysAndMergeKeepingLeftValue);
    runner.Run("Find — поиск имени по числовому ключу", FindStringValuesByIntegerKey);
    runner.Run("Remove — удаление узла со значением без оператора присваивания", RemoveWithoutValueAssignment);
    runner.Run("Reduce — значение и аккумулятор типа unique_ptr", ReduceWithMoveOnlyValueAndAccumulator);
}
