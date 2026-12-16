#include "Tests.h"
#include <memory>
#include <string>

namespace {
    using Tree = Test::IntTree;
    using Test::CheckKeys;
    using Test::MakeTree;

    void SixOrders() {
        auto tree = MakeTree({{{8, 8}, std::nullopt}, {{4, 4}, 8}, {{12, 12}, 8}, {{6, 6}, 4}});
        CheckKeys(tree, {8, 4, 6, 12}, TraversalOrder::KLP);
        CheckKeys(tree, {8, 12, 4, 6}, TraversalOrder::KPL);
        CheckKeys(tree, {6, 4, 12, 8}, TraversalOrder::LPK);
        CheckKeys(tree, {4, 6, 8, 12}, TraversalOrder::LKP);
        CheckKeys(tree, {12, 6, 4, 8}, TraversalOrder::PLK);
        CheckKeys(tree, {12, 8, 6, 4}, TraversalOrder::PKL);

        CheckKeys(tree, {12, 8, 6, 4}, {TreePart::Right, TreePart::Root, TreePart::Left});
        THROWS(std::invalid_argument, (TraversalOrder{TreePart::Root, TreePart::Right,
                                                      static_cast<TreePart>(-1)}));
    }

    void InterfacesAndEnumerator() {
        auto tree = MakeTree({{{2, 200}, std::nullopt}, {{1, 1}, 2}, {{3, 3}, 2}});
        const ICollection<Tree::Entry, int>& collection = tree;
        CHECK(collection.GetCount() == 3 && collection.Contains(3));
        CHECK(collection.Get(1).key == 2 && collection.Get(1).value == 200);
        THROWS(std::out_of_range, collection.Get(3));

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

    void FunctionalOperations() {
        auto tree = MakeTree({{{2, 20}, std::nullopt}, {{1, 10}, 2}, {{3, 30}, 2}});
        auto mapped = tree.Map([](const Tree::Entry& entry) {
            return Tree::Entry{entry.key % 2, -entry.value};
        });
        CheckKeys(mapped, {0, 1});
        CHECK(mapped.CheckInvariants());
        CHECK(*mapped.Find(0) == -20 && *mapped.Find(1) == -10);

        auto filtered = tree.Where([](const Tree::Entry& entry) { return entry.value >= 20; });
        CheckKeys(filtered, {2, 3});
        CHECK(filtered.CheckInvariants() && *filtered.Find(3) == 30);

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
        CHECK(tree.GetCount() == 3 && tree.CheckInvariants());
    }

    void SubtreeShapeAndIndependence() {
        auto tree = MakeTree({{{8, 8}, std::nullopt}, {{4, 4}, 8}, {{12, 12}, 8}, {{6, 6}, 4}});
        auto branch = tree.GetSubtree(4);
        CheckKeys(branch, {4, 6}, TraversalOrder::KLP);
        CHECK(tree.ContainsSubtree(branch));
        CHECK(tree.ContainsSubtree(tree) && tree.ContainsSubtree(Tree()));
        CHECK(!Tree().ContainsSubtree(tree));
        CHECK(!tree.ContainsSubtree(MakeTree({{{6, 6}, std::nullopt}, {{4, 4}, 6}})));
        CHECK(!tree.ContainsSubtree(MakeTree({{{4, 4}, std::nullopt}})));
        CHECK(tree.GetSubtree(12).GetCount() == 1);
        THROWS(std::out_of_range, tree.GetSubtree(99));

        CHECK(branch.Remove(6) && branch.Insert(5, 50));
        CHECK(tree.Contains(6) && !tree.Contains(5) && tree.CheckInvariants());
    }

    void EqualityAndMerge() {
        auto left = MakeTree({{{1, 1}, std::nullopt}, {{2, 2}, 1}});
        auto same = MakeTree({{{2, 20}, std::nullopt}, {{1, 10}, 2}});
        auto other = MakeTree({{{2, 20}, std::nullopt}, {{3, 30}, 2}});
        CHECK(left == same && !(left != same));
        CHECK(left != other && left != Tree());
        auto merged = left + other;
        CheckKeys(merged, {1, 2, 3});
        CHECK(merged.CheckInvariants());
        CHECK(*merged.Find(2) == 2 && *merged.Find(3) == 30);
        CHECK(left.GetCount() == 2 && other.GetCount() == 2);
    }

    void RecordsWithKeys() {
        using Catalog = AVLTree<int, std::string>;
        auto catalog = Catalog::FromPairs(Test::MakeArray<Catalog::ParentPair>({
            {{5, "Андрей"}, 10}, {{10, "Ирина"}, std::nullopt}
        }));
        CHECK(catalog.GetCount() == 2 && catalog.CheckInvariants());
        CHECK(catalog.Get(0).key == 5 && catalog.Get(0).value == "Андрей");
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

    void DeleteWithoutAssigningValue() {
        AVLTree<int, NonAssignable> tree;
        CHECK(tree.Insert(2, NonAssignable(20)));
        CHECK(tree.Insert(1, NonAssignable(10)));
        CHECK(tree.Insert(3, NonAssignable(30)));
        CHECK(tree.Remove(2));
        CHECK(tree.Get(1).value.value == 30 && tree.CheckInvariants());
    }

    void MoveOnlyValueAndAccumulator() {
        AVLTree<std::string, std::unique_ptr<int>> tree;
        CHECK(tree.Insert("b", std::make_unique<int>(20)));
        CHECK(tree.Insert("a", std::make_unique<int>(10)));
        CHECK(tree.Insert("c", std::make_unique<int>(30)));
        CHECK(tree.Remove("b") && tree.CheckInvariants());
        CHECK(**tree.Find("c") == 30);
        auto sum = tree.Reduce([](const auto& entry, std::unique_ptr<int> result) {
            *result += *entry.value;
            return result;
        }, std::make_unique<int>(0));
        CHECK(*sum == 40);
    }

}

void RunOperationTests(Test::Runner& runner) {
    runner.Run("Шесть обходов", SixOrders);
    runner.Run("Интерфейсы коллекции и перечислителя", InterfacesAndEnumerator);
    runner.Run("Map, Where и Reduce", FunctionalOperations);
    runner.Run("Форма и независимость поддерева", SubtreeShapeAndIndependence);
    runner.Run("Сравнение и слияние", EqualityAndMerge);
    runner.Run("Импорт и поиск записей по идентификатору", RecordsWithKeys);
    runner.Run("Удаление для типа без оператора присваивания", DeleteWithoutAssigningValue);
    runner.Run("Перемещаемые значения и аккумулятор", MoveOnlyValueAndAccumulator);
}
