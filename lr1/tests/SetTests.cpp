#include "Tests.h"
#include "set/Set.h"
#include <algorithm>
#include <array>
#include <limits>
#include <memory>
#include <string>

template <class T>
static Set<T> makeSet(std::initializer_list<T> items) {
    return Set<T>(DynamicArray<T>(items.begin(), static_cast<int>(items.size())));
}

static void test_Set_Collection() {
    SUITE("Set / ICollection");
    Set<int> values;
    ICollection<int>& collection = values;
    CHECK("Пустое множество", collection.GetCount() == 0);
    CHECK("Вставка", collection.Insert(4));
    CHECK("Повторная вставка", !collection.Insert(4));
    CHECK("Проверка принадлежности", collection.Contains(4));
    CHECK("Размер после повтора", collection.GetCount() == 1);
    CHECK("Удаление", collection.Remove(4));
    CHECK("Повторное удаление", !collection.Remove(4));
    CHECK("Элемент отсутствует", !values.Contains(4));
    CHECK("Размер после удаления", values.GetCount() == 0);
}

static void test_Set_Boundaries() {
    SUITE("Set / Пустое множество и один элемент");
    const Set<int> empty;
    const auto one = makeSet<int>({-1, -1, -1});
    CHECK("Только повторы", one.GetCount() == 1 && one.Contains(-1));
    CHECK("Пустое подмножество пустого", empty.IsSubsetOf(empty));
    CHECK("Объединение с собой", one.Union(one) == one);
    CHECK("Пересечение с собой", one.Intersection(one) == one);
    CHECK("Разность с пустым слева", empty.Difference(one) == empty);
    CHECK("Пустой массив", makeSet<int>({}) == empty);
    CHECK("Map пустого множества", empty.Map<int>([](int x) { return x; }) == empty);
    CHECK("Where пустого множества", empty.Where([](int) { return true; }) == empty);
}

static void test_Set_Strings() {
    SUITE("Set / Строки и копирование");
    std::string words[] = {"яблоко", "груша", "яблоко"};
    DynamicArray<std::string> input(words, 3);
    Set<std::string> values(input);
    CHECK("Повторы в массиве", values.GetCount() == 2);
    CHECK("Дубликат строки", !values.Insert("яблоко"));
    CHECK("Новая строка", values.Insert("слива") && values.Contains("слива"));
    CHECK("Удаление строки", values.Remove("груша") && !values.Remove("груша"));
    CHECK("Осталось две строки", !values.Contains("груша") && values.GetCount() == 2);
    CHECK("Исходный массив сохранён", input.GetSize() == 3 && input[1] == "груша");
    auto copy = values;
    CHECK("Копия равна оригиналу", copy == values);
    CHECK("Независимая копия", copy.Remove("яблоко") && copy != values && values.Contains("яблоко"));
}

static void test_Set_Operations() {
    const auto a = makeSet<int>({4, 1, 2});
    const auto b = makeSet<int>({5, 2, 4});
    const auto common = makeSet<int>({2, 4});
    const Set<int> empty;
    SUITE("Set / Union, Intersection, Difference");
    CHECK("Объединение", a.Union(b) == makeSet<int>({1, 2, 4, 5}));
    CHECK("Перестановка операндов", a.Union(b) == b.Union(a));
    CHECK("Объединение с пустым", a.Union(empty) == a);
    CHECK("Пересечение", a.Intersection(b) == common);
    CHECK("Пересечение с пустым", a.Intersection(empty) == empty);
    CHECK("Нет общих элементов", a.Intersection(makeSet<int>({0, 3})) == empty);
    CHECK("Разность A и B", a.Difference(b) == makeSet<int>({1}));
    CHECK("Разность B и A", b.Difference(a) == makeSet<int>({5}));
    CHECK("Разность с собой", a.Difference(a) == empty);
    CHECK("Вычитание пустого", a.Difference(empty) == a);
    SUITE("Set / IsSubsetOf, ==, !=");
    CHECK("Общая часть входит в оба множества", common.IsSubsetOf(a) && common.IsSubsetOf(b));
    CHECK("Одинаковый размер без включения", !a.IsSubsetOf(b) && !b.IsSubsetOf(a));
    CHECK("Пустое входит в любое", empty.IsSubsetOf(a));
    CHECK("Непустое не входит в пустое", !a.IsSubsetOf(empty));
    CHECK("Включение в себя", a.IsSubsetOf(a));
    CHECK("Порядок вставки не влияет на равенство", a == makeSet<int>({2, 1, 4}));
    CHECK("Операции сохранили исходные множества", a != b && b == makeSet<int>({2, 4, 5}));
}

struct ByKey {
    int key;
    std::string label;
    bool operator<(const ByKey& other) const { return key < other.key; }
};

static void test_Set_Ordering() {
    SUITE("Set / Пользовательский operator<");
    auto left = makeSet<ByKey>({{7, "первый"}});
    auto right = makeSet<ByKey>({{7, "второй"}});
    CHECK("Дубликат по ключу", !left.Insert({7, "дубликат"}));
    CHECK("Поиск по ключу", left.Contains({7, ""}));
    CHECK("Равенство и включение", left == right && left.IsSubsetOf(right));
    auto merged = left.Union(right);
    std::string label;
    merged.ForEach([&](const ByKey& value) { label = value.label; });
    CHECK("Сохранён первый элемент", merged.GetCount() == 1 && label == "первый");
    CHECK("Удаление по ключу", left.Remove({7, "другая подпись"}) && left.GetCount() == 0);
}

static void test_Set_Functions() {
    SUITE("Set / ForEach, Map, Where, Reduce");
    auto values = makeSet<int>({3, 1, 2, 2});
    DynamicArray<int> order;
    values.ForEach([&](int x) { order.Append(x); });
    CHECK("Обход по возрастанию без повторов", std::ranges::equal(order, std::array{1, 2, 3}));
    Set<int>().ForEach([&](int x) { order.Append(x); });
    CHECK("Пустой обход", order.GetSize() == 3);
    auto mapped = values.Map<std::string>([](int x) { return std::to_string(x % 2); });
    CHECK("Map меняет тип и убирает повторы", mapped == makeSet<std::string>({"0", "1"}));
    CHECK("Where оставляет подходящие элементы", values.Where([](int x) { return x > 1; }) == makeSet<int>({2, 3}));
    CHECK("Where без совпадений", values.Where([](int) { return false; }).GetCount() == 0);
    auto digits = values.Reduce([](int x, std::unique_ptr<int> total) {
        *total = 10 * *total + x;
        return total;
    }, std::make_unique<int>(0));
    CHECK("Порядок свёртки и unique_ptr", digits && *digits == 123);
    CHECK("Пустая свёртка", Set<int>().Reduce([](int x, int total) { return x + total; }, 7) == 7);

    SUITE("Set / Пустой std::function");
    CHECK_THROWS("ForEach", std::bad_function_call, values.ForEach({}));
    CHECK_THROWS("Map", std::bad_function_call, values.Map<int>({}));
    CHECK_THROWS("Where", std::bad_function_call, values.Where({}));
    CHECK_THROWS("Reduce", std::bad_function_call, values.Reduce({}, 0));
    CHECK("После исключений множество сохранено", values == makeSet<int>({1, 2, 3}));
}

static void test_Set_Transforms() {
    SUITE("Set / Совпадения и порядок обработки");
    const auto values = makeSet<int>({-2, -1, 0, 1, 2});
    auto squares = values.Map<int>([](int x) { return x * x; });
    CHECK("Квадраты противоположных чисел совпадают", squares == makeSet<int>({0, 1, 4}));
    CHECK("Постоянная функция оставляет один элемент",
          values.Map<int>([](int) { return 7; }) == makeSet<int>({7}));
    CHECK("Отбор одной границы", values.Where([](int x) { return x <= -2; }) == makeSet<int>({-2}));
    CHECK("Отбор всех элементов", values.Where([](int) { return true; }) == values);
    auto digits = squares.Reduce([](int key, int total) { return total * 10 + key; }, 5);
    CHECK("Свёртка начинается с 5 и обходит 0, 1, 4", digits == 5014);
    CHECK("Результат не разделяет данные с оригиналом", squares.Remove(1) && values.Contains(1));

    constexpr int low = std::numeric_limits<int>::min();
    constexpr int high = std::numeric_limits<int>::max();
    auto extremes = makeSet<int>({high, 0, low, high, low});
    CHECK("Границы int без повторов", extremes.GetCount() == 3 && extremes.Contains(high) && extremes.Contains(low));
    CHECK("Удаление обоих крайних значений", extremes.Remove(low) && extremes.Remove(high));
    CHECK("После удаления остался ноль", extremes == makeSet<int>({0}));
}

static void test_Set_Exceptions() {
    SUITE("Set / Исключение на втором элементе");
    auto values = makeSet<int>({3, 1, 2});
    auto rejectTwo = [](int x) {
        if (x == 2)
            throw std::domain_error("2");
        return x;
    };
    CHECK_THROWS("Прерванный обход", std::domain_error, values.ForEach(rejectTwo));
    CHECK_THROWS("Ошибка после преобразования 1", std::domain_error, values.Map<int>(rejectTwo));
    CHECK_THROWS("Ошибка после отбора 1", std::domain_error,
                 values.Where([&](int x) { return rejectTwo(x) > 0; }));
    CHECK_THROWS("Ошибка при частичной свёртке", std::domain_error,
                 values.Reduce([&](int x, int total) { return total + rejectTwo(x); }, 0));
    CHECK("Исходные элементы сохранены", values == makeSet<int>({1, 2, 3}));
    CHECK("Повторная вставка после ошибки", values.Remove(2) && values.Insert(2));
}

// Каждый из пяти битов означает присутствие одного элемента.
static Set<int> fromMask(int bits) {
    Set<int> result;
    for (int i = 0; i < 5; ++i)
        if (bits & (1 << i))
            result.Insert(i);
    return result;
}

static bool allSetPairs() {
    for (int a = 0; a < 32; ++a) {
        for (int b = 0; b < 32; ++b) {
            const auto left = fromMask(a);
            const auto right = fromMask(b);
            if (left.Union(right) != fromMask(a | b)) return false;
            if (left.Intersection(right) != fromMask(a & b)) return false;
            if (left.Difference(right) != fromMask(a & ~b)) return false;
            if (left.IsSubsetOf(right) != ((a & b) == a)) return false;
            if ((left == right) != (a == b)) return false;
        }
    }
    return true;
}

void test_Set() {
    test_Set_Collection();
    test_Set_Boundaries();
    test_Set_Strings();
    test_Set_Operations();
    test_Set_Ordering();
    test_Set_Functions();
    test_Set_Transforms();
    test_Set_Exceptions();
    SUITE("Set / Проверка по битовым маскам");
    CHECK("Все 1024 пары подмножеств пяти элементов", allSetPairs());
}
