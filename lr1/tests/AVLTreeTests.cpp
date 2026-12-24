#include "Tests.h"
#include "interfaces/ICollection.h"
#include "tree/AVLTree.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <random>
#include <set>
#include <span>
#include <string>

using Tree = AVLTree<int, int>;
using Entry = Tree::KeyValue;

struct NoOrdering {};
struct InvalidOrdering {
    void operator<(const InvalidOrdering&) const;
};

template <class K>
concept ValidTreeKey = requires { typename AVLTree<K, int>; };

static_assert(ValidTreeKey<int>);
static_assert(!ValidTreeKey<NoOrdering>);
static_assert(!ValidTreeKey<InvalidOrdering>);
static_assert(!std::derived_from<Tree, ICollection<Entry>>);
static_assert(std::same_as<decltype(&Tree::Insert), bool (Tree::*)(int, int)>);
static_assert(!std::is_invocable_v<decltype(&Tree::Map), Tree&, Entry(*)(const Entry&, int)>);

static Tree makeTree(std::initializer_list<Entry> entries) {
    Tree tree;
    for (const auto& entry : entries)
        tree.Insert(entry.key, entry.value);
    return tree;
}

static bool hasValue(const Tree& tree, int key, int expected) {
    const int* value = tree.Find(key);
    return value && *value == expected;
}

static DynamicArray<int> keys(const Tree& tree) {
    DynamicArray<int> result;
    auto it = tree.GetEnumerator();
    while (it->MoveNext())
        result.Append(it->GetCurrent().key);
    return result;
}

// В ЛКП корень каждой ветви имеет наименьшую глубину. -1 означает ошибку.
static int checkedHeight(std::span<const int> depths, int depth) {
    if (depths.empty())
        return 0;
    auto root = std::min_element(depths.begin(), depths.end());
    if (*root != depth)
        return -1;
    auto index = root - depths.begin();
    int left = checkedHeight(depths.first(index), depth + 1);
    int right = checkedHeight(depths.subspan(index + 1), depth + 1);
    if (left < 0 || right < 0 || std::abs(left - right) > 1)
        return -1;
    return 1 + std::max(left, right);
}

template <class K, class V>
bool validTree(const AVLTree<K, V>& tree) {
    DynamicArray<int> depths;
    const K* previous = nullptr;
    bool ordered = true;
    tree.ForEach([&](const auto& entry, int depth) {
        if (previous && !(*previous < entry.key))
            ordered = false;
        previous = std::addressof(entry.key);
        depths.Append(depth);
    });
    return ordered && static_cast<std::size_t>(depths.GetSize()) == tree.GetCount() &&
           checkedHeight(depths, 0) == tree.GetHeight();
}

static bool hasShape(const Tree& tree, std::initializer_list<std::pair<int, int>> expected) {
    DynamicArray<std::pair<int, int>> actual;
    tree.ForEach([&](const Entry& entry, int depth) {
        actual.Append({entry.key, depth});
    });
    return validTree(tree) && std::ranges::equal(actual, expected);
}

static void test_AVLTree_InsertFind() {
    SUITE("AVLTree / Insert, Find, Contains");
    Tree tree;
    CHECK("Пустое дерево", tree.GetCount() == 0 && tree.GetHeight() == 0 && validTree(tree));
    CHECK("Нет ключа в пустом дереве", !tree.Find(10) && !tree.Contains(10));
    CHECK("Удаление из пустого дерева", !tree.Remove(10));
    CHECK("Вставка корня", tree.Insert(10, 99));
    CHECK("Высота одного узла", tree.GetHeight() == 1);
    CHECK("Повторный ключ отклонён", !tree.Insert(10, -5));
    CHECK("Сохранено первое значение", hasValue(tree, 10, 99));
    CHECK("Дубликат не меняет размер", tree.GetCount() == 1);
    if (int* value = tree.Find(10))
        *value = 42;
    CHECK("Find меняет значение без повторной вставки", hasValue(tree, 10, 42) && tree.GetCount() == 1);
    CHECK("Отсутствующий ключ", !tree.Remove(11) && tree.GetCount() == 1);
    CHECK("Последний узел удалён", tree.Remove(10) && tree.GetCount() == 0 && validTree(tree));

    AVLTree<int, std::string> catalog;
    CHECK("Добавление строки", catalog.Insert(10, "Ирина"));
    CHECK("Вставка слева", catalog.Insert(5, "Андрей"));
    CHECK("Вставка справа", catalog.Insert(12, "Олег"));
    CHECK("Поиск слева", catalog.Find(5) && *catalog.Find(5) == "Андрей");
    CHECK("Поиск справа", catalog.Find(12) && *catalog.Find(12) == "Олег");
    CHECK("Поиск между ключами", !catalog.Find(7));
    CHECK("Строка не перезаписывается", !catalog.Insert(10, "Анна") &&
          catalog.Find(10) && *catalog.Find(10) == "Ирина");
    CHECK("Удаление строки", catalog.Remove(10) && catalog.GetCount() == 2 && validTree(catalog));
}

static void test_AVLTree_BoundaryKeys() {
    SUITE("AVLTree / Границы ключей");
    constexpr int low = std::numeric_limits<int>::min();
    constexpr int high = std::numeric_limits<int>::max();
    auto tree = makeTree({{0, 0}, {low, 1}, {high, 2}});
    CHECK("Минимальный ключ", hasValue(tree, low, 1));
    CHECK("Максимальный ключ", hasValue(tree, high, 2));
    CHECK("Повтор крайнего ключа", !tree.Insert(low, 3) && hasValue(tree, low, 1));
    CHECK("Обход через ноль", std::ranges::equal(keys(tree), std::array{low, 0, high}));
    CHECK("Удаление минимума", tree.Remove(low) && !tree.Contains(low) && validTree(tree));
    CHECK("Удаление максимума", tree.Remove(high) && hasShape(tree, {{0, 0}}));
}

static bool rotation(std::initializer_list<int> values) {
    Tree tree;
    for (int key : values)
        if (!tree.Insert(key, key) || !validTree(tree))
            return false;
    return tree.GetHeight() == 2 && hasShape(tree, {{1, 1}, {2, 0}, {3, 1}});
}

static void test_AVLTree_Rotations() {
    SUITE("AVLTree / Повороты");
    CHECK("LL — правый", rotation({3, 2, 1}));
    CHECK("RR — левый", rotation({1, 2, 3}));
    CHECK("LR — левый и правый", rotation({3, 1, 2}));
    CHECK("RL — правый и левый", rotation({1, 3, 2}));
}

static void test_AVLTree_Remove() {
    SUITE("AVLTree / Remove");
    Tree tree = makeTree({{8, 8}, {4, 4}, {12, 12}, {6, 6}});
    CHECK("Узел с правым ребёнком", tree.Remove(4) && !tree.Contains(4) &&
          hasShape(tree, {{6, 1}, {8, 0}, {12, 1}}));
    CHECK("Лист", tree.Remove(12) && hasShape(tree, {{6, 1}, {8, 0}}));
    CHECK("Узел с левым ребёнком", tree.Remove(8) && hasShape(tree, {{6, 0}}));
    tree = makeTree({{5, 5}, {3, 3}, {8, 8}, {7, 7}, {9, 9}});
    CHECK("Корень с двумя детьми", tree.Remove(5) && tree.GetCount() == 4 &&
          hasShape(tree, {{3, 1}, {7, 0}, {8, 1}, {9, 2}}));
    tree = makeTree({{5, 5}, {2, 2}, {8, 8}, {7, 7}, {9, 9}});
    CHECK("Одиночный поворот", tree.Remove(2) && hasShape(tree, {{5, 1}, {7, 2}, {8, 0}, {9, 1}}));
    tree = makeTree({{5, 5}, {2, 2}, {8, 8}, {7, 7}});
    CHECK("Двойной поворот", tree.Remove(2) && hasShape(tree, {{5, 1}, {7, 0}, {8, 1}}));
    tree = makeTree({{8, 80}, {4, 40}, {14, 140}, {2, 20}, {6, 60}, {10, 100}, {16, 160}, {11, 110}});
    CHECK("Удаление с глубоким преемником", tree.Remove(8) && !tree.Contains(8));
    CHECK("Значение преемника", hasValue(tree, 10, 100));
    CHECK("Правый ребёнок преемника", hasValue(tree, 11, 110));
    CHECK("Форма после переноса", hasShape(tree, {{2, 2}, {4, 1}, {6, 2}, {10, 0}, {11, 2}, {14, 1}, {16, 2}}));
}

static void test_AVLTree_CopyMove() {
    SUITE("AVLTree / Копирование и перемещение");
    Tree source = makeTree({{2, 2}, {1, 1}, {3, 3}});
    Tree copy(source);
    CHECK("Копия сохраняет форму и значения", copy == source && copy.ContainsSubtree(source) && hasValue(copy, 2, 2));
    CHECK("Удаление из копии не меняет оригинал", copy.Remove(1) && source.Contains(1));
    copy = source;
    CHECK("Присваивание копии", copy == source && validTree(copy));
    Tree& same = copy;
    copy = same;
    CHECK("Самоприсваивание", copy == source);
    copy = std::move(same);
    CHECK("Перемещение в себя", copy == source && validTree(copy));
    Tree moved(std::move(copy));
    CHECK("Конструктор перемещения", moved == source && copy.GetCount() == 0 && validTree(copy));
    CHECK("Повторная вставка в исходное дерево", copy.Insert(9, 9));
    copy = std::move(moved);
    CHECK("Присваивание перемещением", copy == source && validTree(copy));
    CHECK("Источник пуст", moved.GetCount() == 0 && validTree(moved));
    copy = Tree();
    CHECK("Замена пустым деревом", copy.GetCount() == 0 && validTree(copy));
}

static void test_AVLTree_ForEach() {
    SUITE("AVLTree / ForEach");
    auto tree = makeTree({{8, 80}, {4, 40}, {12, 120}, {6, 60}, {10, 100}});
    std::string order;
    int sum = 0;
    tree.ForEach([&](const Entry& item) {
        order += std::to_string(item.key) + " ";
        sum += item.value;
    });
    CHECK("Порядок ЛКП", order == "4 6 8 10 12 ");
    CHECK("Значения всех записей", sum == 400);
    CHECK("Глубина каждого узла", hasShape(tree, {{4, 1}, {6, 2}, {8, 0}, {10, 2}, {12, 1}}));
    int calls = 0;
    Tree().ForEach([&](const Entry&) { ++calls; });
    CHECK("Пустое дерево не вызывает обработчик", calls == 0);
}

static void test_AVLTree_Enumerator() {
    SUITE("AVLTree / GetEnumerator, MoveNext, GetCurrent, Reset");
    auto tree = makeTree({{2, 200}, {1, 1}, {3, 3}});
    auto it = tree.GetEnumerator();
    static_assert(std::same_as<decltype(it->GetCurrent()), const Entry&>);
    CHECK_THROWS("До начала обхода", std::out_of_range, it->GetCurrent());
    CHECK("Первый ключ", it->MoveNext() && it->GetCurrent().key == 1);
    CHECK("Вторая запись", it->MoveNext() && it->GetCurrent().key == 2 && it->GetCurrent().value == 200);
    it->Reset();
    CHECK_THROWS("После Reset", std::out_of_range, it->GetCurrent());
    CHECK("Начинаем с первого", it->MoveNext() && it->GetCurrent().key == 1);
    CHECK("Второй ключ", it->MoveNext() && it->GetCurrent().key == 2);
    CHECK("Последний ключ", it->MoveNext() && it->GetCurrent().key == 3);
    CHECK("Конец обхода", !it->MoveNext() && !it->MoveNext());
    CHECK_THROWS("За концом обхода", std::out_of_range, it->GetCurrent());
    it->Reset();
    auto other = tree.GetEnumerator();
    CHECK("Reset после конца", it->MoveNext() && it->GetCurrent().key == 1);
    CHECK("Два независимых обхода", it->MoveNext() && other->MoveNext() &&
          it->GetCurrent().key == 2 && other->GetCurrent().key == 1);
    Tree empty;
    auto end = empty.GetEnumerator();
    CHECK("Нет записей", !end->MoveNext());
    end->Reset();
    CHECK_THROWS("Пустое дерево", std::out_of_range, end->GetCurrent());
}

static void test_AVLTree_Map() {
    SUITE("AVLTree / Map");
    auto tree = makeTree({{2, 20}, {1, 10}, {3, 30}});
    auto mapped = tree.Map([](const Entry& entry) {
        return Entry{entry.key % 2, -entry.value};
    });
    CHECK("Новые ключи", std::ranges::equal(keys(mapped), std::array{0, 1}));
    CHECK("Новое значение", hasValue(mapped, 0, -20));
    CHECK("При совпадении ключей остаётся первая запись", hasValue(mapped, 1, -10));
    CHECK("Баланс результата", validTree(mapped));
    CHECK("Исходные данные сохранены", hasValue(tree, 1, 10) && tree.GetCount() == 3);
    CHECK("Пустое дерево", Tree().Map([](const Entry& e) { return e; }).GetCount() == 0);
    CHECK_THROWS("Ошибка преобразования", std::runtime_error,
        tree.Map([](const Entry&) -> Entry { throw std::runtime_error("map"); }));
    CHECK("Исходное дерево после ошибки", validTree(tree) && tree.GetCount() == 3);
}

static void test_AVLTree_Where() {
    SUITE("AVLTree / Where");
    auto tree = makeTree({{1, 10}, {2, 20}, {3, 30}});
    auto filtered = tree.Where([](const Entry& e) { return e.value >= 20; });
    CHECK("Отбор по значению", std::ranges::equal(keys(filtered), std::array{2, 3}));
    CHECK("Ключ и значение сохранены", hasValue(filtered, 3, 30) && validTree(filtered));
    CHECK("Нет совпадений", tree.Where([](const Entry&) { return false; }).GetCount() == 0);
    CHECK("Все записи подходят", tree.Where([](const Entry&) { return true; }) == tree);
    CHECK_THROWS("Ошибка предиката", std::logic_error,
        tree.Where([](const Entry&) -> bool { throw std::logic_error("where"); }));
    CHECK("Оригинал не изменён", tree.GetCount() == 3 && hasValue(tree, 1, 10));
}

static void test_AVLTree_Reduce() {
    SUITE("AVLTree / Reduce");
    auto tree = makeTree({{2, 20}, {1, 10}, {3, 30}});
    auto joined = tree.Reduce([](const Entry& e, std::string text) {
        return text + std::to_string(e.value);
    }, std::string{});
    CHECK("Свёртка в порядке ЛКП", joined == "102030");
    auto combine = [](const Entry& entry, int accumulator) {
        return 2 * entry.key + 3 * accumulator;
    };
    CHECK("Сначала запись, затем аккумулятор", tree.Reduce(combine, 4) == 144);
    CHECK("Пустое дерево возвращает initial", Tree().Reduce(combine, 20) == 20);
    CHECK_THROWS("Ошибка свёртки", std::overflow_error,
        tree.Reduce([](const Entry&, int) -> int { throw std::overflow_error("reduce"); }, 0));
}

static void test_AVLTree_EmptyFunctions() {
    SUITE("AVLTree / Пустой std::function");
    auto tree = makeTree({{1, 10}});
    CHECK_THROWS("ForEach", std::bad_function_call, tree.ForEach(std::function<void(const Entry&)>{}));
    CHECK_THROWS("ForEach с глубиной", std::bad_function_call, tree.ForEach(std::function<void(const Entry&, int)>{}));
    CHECK_THROWS("Map", std::bad_function_call, tree.Map({}));
    CHECK_THROWS("Where", std::bad_function_call, tree.Where({}));
    CHECK_THROWS("Reduce", std::bad_function_call, tree.Reduce({}, 0));
}

static void test_AVLTree_Subtree() {
    SUITE("AVLTree / GetSubtree, ContainsSubtree");
    auto tree = makeTree({{8, 8}, {4, 4}, {12, 12}, {6, 6}});
    auto branch = tree.GetSubtree(4);
    CHECK("Форма копии", hasShape(branch, {{4, 0}, {6, 1}}));
    CHECK("Ветвь входит в дерево", tree.ContainsSubtree(branch));
    CHECK("Дерево входит в себя", tree.ContainsSubtree(tree));
    CHECK("Пустой образец входит", tree.ContainsSubtree(Tree()));
    CHECK("Пустой образец в пустом дереве", Tree().ContainsSubtree(Tree()));
    CHECK("В пустом дереве нет ветвей", !Tree().ContainsSubtree(tree));
    CHECK("Корень не найден", !tree.ContainsSubtree(makeTree({{7, 7}})));
    CHECK("Другой порядок узлов", !tree.ContainsSubtree(makeTree({{6, 6}, {4, 4}})));
    CHECK("Не хватает ребёнка", !tree.ContainsSubtree(makeTree({{4, 4}})));
    CHECK("Отличается ключ ребёнка", !tree.ContainsSubtree(makeTree({{4, 4}, {5, 5}})));
    CHECK("Значения могут отличаться", tree.ContainsSubtree(makeTree({{4, 40}, {6, 60}})));
    CHECK("Лист", tree.GetSubtree(12).GetCount() == 1);
    CHECK_THROWS("Ключ отсутствует", std::out_of_range, tree.GetSubtree(99));
    CHECK_THROWS("Нет корня", std::out_of_range, Tree().GetSubtree(1));
    CHECK("Редактирование копии", branch.Remove(6) && branch.Insert(5, 50) && branch.GetCount() == 2);
    CHECK("Оригинал не затронут", tree.GetCount() == 4 && tree.Contains(6) && !tree.Contains(5) && validTree(tree));
}

static void test_AVLTree_Operators() {
    SUITE("AVLTree / ==, !=, +");
    auto left = makeTree({{1, 1}, {2, 2}});
    auto same = makeTree({{2, 20}, {1, 10}});
    auto right = makeTree({{2, 20}, {3, 30}});
    CHECK("Равенство по ключам", left == same && !(left != same));
    CHECK("Разные ключи", left != right);
    CHECK("Разный размер", left != Tree());
    CHECK("Пустые деревья равны", Tree() == Tree());
    auto merged = left + right;
    CHECK("Ключи объединения", std::ranges::equal(keys(merged), std::array{1, 2, 3}) && validTree(merged));
    CHECK("Приоритет левого значения", hasValue(merged, 2, 2));
    CHECK("Новое значение справа", hasValue(merged, 3, 30));
    CHECK("Оба дерева сохранены", left.GetCount() == 2 && right.GetCount() == 2);
    CHECK("Слияние с пустым деревом", left + Tree() == left && Tree() + right == right);
    CHECK("Слияние с собой", left + left == left);
}

struct NonAssignable {
    int value;
    NonAssignable(int number) : value(number) {}
    NonAssignable(const NonAssignable&) = default;
    NonAssignable& operator=(const NonAssignable&) = delete;
};

static void test_AVLTree_MoveOnly() {
    SUITE("AVLTree / Значения с ограничениями на копирование");
    AVLTree<int, NonAssignable> values;
    values.Insert(2, {20});
    values.Insert(1, {10});
    values.Insert(3, {30});
    CHECK("Remove без присваивания значения", values.Remove(2) &&
          values.Find(3) && values.Find(3)->value == 30 && validTree(values));

    using PointerTree = AVLTree<int, std::unique_ptr<int>>;
    PointerTree tree;
    CHECK("Вставка unique_ptr", tree.Insert(4, std::make_unique<int>(40)));
    auto mapped = tree.Map([](const PointerTree::KeyValue& entry) {
        return PointerTree::KeyValue{entry.key + 1, std::make_unique<int>(*entry.value + 2)};
    });
    CHECK("Map создал новое значение", mapped.Find(5) && *mapped.Find(5) && **mapped.Find(5) == 42 && validTree(mapped));
    CHECK("Исходный указатель сохранён", tree.Find(4) && *tree.Find(4) && **tree.Find(4) == 40);

    AVLTree<std::string, std::unique_ptr<int>> names;
    names.Insert("b", std::make_unique<int>(20));
    names.Insert("a", std::make_unique<int>(10));
    names.Insert("c", std::make_unique<int>(30));
    CHECK("Удаление со строковым ключом", names.Remove("b") && validTree(names));
    CHECK("Значение преемника", names.Find("c") && *names.Find("c") && **names.Find("c") == 30);
    auto sum = names.Reduce([](const auto& entry, std::unique_ptr<int> result) {
        *result += *entry.value;
        return result;
    }, std::make_unique<int>(0));
    CHECK("Reduce с unique_ptr", sum && *sum == 40);
}

static void test_AVLTree_RebalanceAfterRemove() {
    SUITE("AVLTree / Балансировка после удаления");
    Tree tree;
    for (int key : {5, 3, 8, 2, 4, 7, 10, 1, 6, 9, 11, 12})
        tree.Insert(key, 10 * key);
    CHECK("До удаления высота равна 5", tree.GetHeight() == 5 && validTree(tree));
    CHECK("Удаление листа 4", tree.Remove(4));
    CHECK("Первый поворот поднимает 2 вместо 3",
          hasShape(tree.GetSubtree(2), {{1, 1}, {2, 0}, {3, 1}}));
    CHECK("Второй поворот поднимает 8 вместо 5",
          hasShape(tree, {{1, 3}, {2, 2}, {3, 3}, {5, 1}, {6, 3}, {7, 2},
                          {8, 0}, {9, 2}, {10, 1}, {11, 2}, {12, 3}}));
    CHECK("Высота уменьшилась на один", tree.GetHeight() == 4);
    CHECK("Ветвь 7 перенесена вместе с ребёнком 6", hasValue(tree, 7, 70) && hasValue(tree, 6, 60));
    CHECK("Повторное удаление не меняет размер", !tree.Remove(4) && tree.GetCount() == 11);
    CHECK("Удалённый ключ можно вставить с новым значением", tree.Insert(4, 41) && hasValue(tree, 4, 41));
    CHECK("После повторной вставки дерево сбалансировано", validTree(tree));

    tree = makeTree({{4, 4}, {2, 2}, {5, 5}, {1, 1}, {3, 3}});
    CHECK("Нулевой баланс левого ребёнка при удалении справа",
          tree.Remove(5) && hasShape(tree, {{1, 1}, {2, 0}, {3, 2}, {4, 1}}));
    tree = makeTree({{4, 4}, {2, 2}, {5, 5}, {3, 3}});
    CHECK("Двойной поворот LR при удалении справа",
          tree.Remove(5) && hasShape(tree, {{2, 1}, {3, 0}, {4, 1}}));
}

static void test_AVLTree_TransformationOrder() {
    SUITE("AVLTree / Изменение ключей и прерывание обхода");
    auto tree = makeTree({{2, 20}, {3, 30}, {1, 10}});
    auto reversed = tree.Map([](const Entry& item) { return Entry{-item.key, item.value}; });
    CHECK("После смены знака ключи упорядочены заново", std::ranges::equal(keys(reversed), std::array{-3, -2, -1}));
    CHECK("Значения следуют за ключами", hasValue(reversed, -3, 30) && hasValue(reversed, -1, 10));
    auto one = tree.Map([](const Entry& item) { return Entry{0, item.value}; });
    CHECK("Все ключи совпали, осталась первая запись ЛКП", one.GetCount() == 1 && hasValue(one, 0, 10));
    auto leaves = tree.Where([](const Entry& item) { return item.key != 2; });
    CHECK("Отбор без корня сохраняет обе ветви", std::ranges::equal(keys(leaves), std::array{1, 3}) && validTree(leaves));
    CHECK("Изменения результата не затрагивают исходное дерево", leaves.Remove(1) && tree.Contains(1));

    DynamicArray<int> visited;
    auto stopAtTwo = [&](const Entry& item) {
        visited.Append(item.key);
        if (item.key == 2)
            throw std::domain_error("key 2");
        return item;
    };
    CHECK_THROWS("Исключение после первой вставки в Map", std::domain_error, tree.Map(stopAtTwo));
    CHECK("Обработка остановлена до ключа 3", std::ranges::equal(visited, std::array{1, 2}));
    CHECK("После прерывания доступен полный обход", std::ranges::equal(keys(tree), std::array{1, 2, 3}));
    CHECK("После прерывания можно изменять дерево", tree.Remove(2) && validTree(tree));
}

// 5! порядков вставки и для каждого из них 5! порядков удаления.
static bool allOrders() {
    std::array<int, 5> insert = {1, 2, 3, 4, 5};
    do {
        Tree original;
        for (int key : insert)
            if (!original.Insert(key, 10 * key) || !validTree(original))
                return false;
        std::array<int, 5> remove = {1, 2, 3, 4, 5};
        do {
            Tree tree(original);
            for (int key : remove) {
                if (!tree.Remove(key) || tree.Contains(key) || !validTree(tree))
                    return false;
                for (int remaining : keys(tree))
                    if (!hasValue(tree, remaining, 10 * remaining))
                        return false;
            }
            if (tree.GetCount() != 0 || original.GetCount() != 5)
                return false;
        } while (std::next_permutation(remove.begin(), remove.end()));
    } while (std::next_permutation(insert.begin(), insert.end()));
    return true;
}

static bool orderedOperations() {
    Tree tree;
    for (int i = 0; i < 4096; ++i)
        if (!tree.Insert(i, -i))
            return false;
    if (tree.GetHeight() > 15 || tree.GetCount() != 4096 || !validTree(tree))
        return false;
    int next = 0;
    bool correct = true;
    tree.ForEach([&](const Entry& entry) {
        if (entry.key != next || entry.value != -next)
            correct = false;
        ++next;
    });
    if (!correct || next != 4096)
        return false;
    for (int i = 4095; i >= 0; --i)
        if (!tree.Remove(i))
            return false;
    return tree.GetCount() == 0 && validTree(tree);
}

static bool randomOperations() {
    Tree tree;
    std::set<int> expected;
    std::mt19937 random(42);
    std::uniform_int_distribution<int> key(-100, 100);
    for (int i = 0; i < 5000; ++i) {
        int value = key(random);
        switch (random() % 3) {
            case 0: if (tree.Insert(value, -value) != expected.insert(value).second) return false; break;
            case 1: if (tree.Remove(value) != (expected.erase(value) == 1)) return false; break;
            case 2: if (tree.Contains(value) != expected.contains(value)) return false; break;
        }
        if (tree.GetCount() != expected.size() || !validTree(tree))
            return false;
    }
    return std::ranges::equal(keys(tree), expected);
}

void test_AVLTree() {
    test_AVLTree_InsertFind();
    test_AVLTree_BoundaryKeys();
    test_AVLTree_Rotations();
    test_AVLTree_Remove();
    test_AVLTree_RebalanceAfterRemove();
    test_AVLTree_CopyMove();
    test_AVLTree_ForEach();
    test_AVLTree_Enumerator();
    test_AVLTree_Map();
    test_AVLTree_Where();
    test_AVLTree_Reduce();
    test_AVLTree_TransformationOrder();
    test_AVLTree_EmptyFunctions();
    test_AVLTree_Subtree();
    test_AVLTree_Operators();
    test_AVLTree_MoveOnly();
    SUITE("AVLTree / Последовательности операций");
    CHECK("Все 14 400 сочетаний вставки и удаления пяти ключей", allOrders());
    CHECK("4096 вставок и удаление в обратном порядке", orderedOperations());
    CHECK("5000 случайных операций со сверкой по std::set", randomOperations());
}
