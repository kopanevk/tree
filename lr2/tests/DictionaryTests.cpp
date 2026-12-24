#include "Tests.h"
#include "../lib/dictionaries/Dictionary.h"
#include "../lib/dictionaries/HashTable.h"
#include <map>
#include <memory>
#include <random>
#include <string>

static void test_Dictionary_Operations(IDictionary<int, std::string>& dictionary) {
    CHECK("Пустой словарь", dictionary.GetCount() == 0);
    CHECK("Отсутствующий ключ", !dictionary.ContainsKey(4));
    CHECK_THROWS("Get отсутствующего ключа", std::out_of_range, dictionary.Get(4));
    CHECK_THROWS("Remove отсутствующего ключа", std::out_of_range, dictionary.Remove(4));

    dictionary.Add(4, "four");
    dictionary.Add(2, "two");
    dictionary.Add(4, "new value");
    CHECK("ContainsKey находит оба ключа", dictionary.ContainsKey(4) && dictionary.ContainsKey(2));
    CHECK("Повторный Add заменяет значение",
          dictionary.GetCount() == 2 && dictionary.Get(4) == "new value");

    auto* value = dictionary.Find(2);
    CHECK("Find возвращает адрес значения", value != nullptr);
    if (value)
        *value = "updated";
    const auto& readOnly = dictionary;
    CHECK("Изменение через Find видно в константном словаре", readOnly.Get(2) == "updated");
    CHECK("Константный Find не нашёл ключ", readOnly.Find(1) == nullptr);
    dictionary.Remove(4);
    CHECK("Удаление существующего ключа", dictionary.GetCount() == 1 && !dictionary.ContainsKey(4));
    CHECK_THROWS("Get после удаления ключа", std::out_of_range, dictionary.Get(4));
}

static void test_Dictionary_Enumerator(IDictionary<int, int>& dictionary) {
    auto empty = dictionary.GetEnumerator();
    CHECK("Обход пустого словаря", !empty->MoveNext());
    CHECK_THROWS("GetCurrent у пустого словаря", std::out_of_range, empty->GetCurrent());

    dictionary.Add(9, 90);
    dictionary.Add(8, 80);
    dictionary.Add(1, 10);
    auto enumerator = dictionary.GetEnumerator();
    CHECK_THROWS("GetCurrent перед первым шагом", std::out_of_range, enumerator->GetCurrent());
    std::map<int, int> visited;
    bool unique = true;
    while (enumerator->MoveNext()) {
        const auto& entry = enumerator->GetCurrent();
        if (!visited.emplace(entry.key, entry.value).second)
            unique = false;
    }
    CHECK("Ключи не повторяются", unique);
    const std::map<int, int> expected{{1, 10}, {8, 80}, {9, 90}};
    CHECK("Получены все пары ключей и значений", visited == expected);
    CHECK("Повторный шаг после конца", !enumerator->MoveNext());
    CHECK_THROWS("GetCurrent после конца", std::out_of_range, enumerator->GetCurrent());
    enumerator->Reset();
    CHECK_THROWS("GetCurrent сразу после Reset", std::out_of_range, enumerator->GetCurrent());
    CHECK("Первый шаг после Reset", enumerator->MoveNext());
}

static void test_Dictionary_MovableValues(IDictionary<int, std::unique_ptr<int>>& dictionary) {
    dictionary.Add(1, std::make_unique<int>(10));
    dictionary.Add(1, std::make_unique<int>(20));
    CHECK("Повторная вставка заменяет unique_ptr",
          dictionary.GetCount() == 1 && dictionary.Get(1) && *dictionary.Get(1) == 20);
}

static void test_Dictionary_RandomOperations() {
    SUITE("Dictionary и HashTable / Сравнение со std::map");
    HashTable<int, int> hash;
    Dictionary<int, int> tree;
    std::map<int, int> expected;
    std::mt19937 generator(42);
    bool sizesMatch = true;
    for (int i = 0; i < 1500; ++i) {
        const int key = static_cast<int>(generator() % 128);
        if (generator() % 3 != 0) {
            expected[key] = i;
            hash.Add(key, i);
            tree.Add(key, i);
        } else if (expected.erase(key) != 0) {
            hash.Remove(key);
            tree.Remove(key);
        }
        if (hash.GetCount() != expected.size() || tree.GetCount() != expected.size())
            sizesMatch = false;
    }
    CHECK("Размеры совпадают после каждой из 1500 операций", sizesMatch);

    bool absent = true;
    bool valuesMatch = true;
    for (int key = 0; key < 128; ++key) {
        const auto it = expected.find(key);
        if (it == expected.end()) {
            if (hash.ContainsKey(key) || tree.ContainsKey(key))
                absent = false;
        } else if (hash.Get(key) != it->second || tree.Get(key) != it->second) {
            valuesMatch = false;
        }
    }
    CHECK("Отсутствующие ключи совпадают", absent);
    CHECK("Все сохранённые значения совпадают", valuesMatch);
}

void test_Dictionary() {
    SUITE("Dictionary / Add, Find, Get, ContainsKey, Remove");
    Dictionary<int, std::string> tree;
    test_Dictionary_Operations(tree);
    SUITE("HashTable / Add, Find, Get, ContainsKey, Remove");
    HashTable<int, std::string> hash;
    test_Dictionary_Operations(hash);

    SUITE("Dictionary / GetEnumerator, MoveNext, GetCurrent, Reset");
    Dictionary<int, int> treeEntries;
    test_Dictionary_Enumerator(treeEntries);
    SUITE("HashTable / Обход цепочки коллизий");
    auto sameBucket = [](int) { return std::size_t{0}; };
    HashTable<int, int, decltype(sameBucket)> hashEntries;
    test_Dictionary_Enumerator(hashEntries);

    SUITE("Dictionary / Перемещаемые значения");
    Dictionary<int, std::unique_ptr<int>> treePointers;
    test_Dictionary_MovableValues(treePointers);
    SUITE("HashTable / Перемещаемые значения");
    HashTable<int, std::unique_ptr<int>> hashPointers;
    test_Dictionary_MovableValues(hashPointers);

    test_Dictionary_RandomOperations();
}
