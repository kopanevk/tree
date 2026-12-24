#include "Tests.h"
#include "../lib/dictionaries/HashTable.h"
#include "../lib/index/AlphabeticIndex.h"

static void test_HashTable_WordHashValues() {
    SUITE("HashTable / WordHash для латиницы и кириллицы");
    const WordHash hash;
    CHECK("Хеш латинской буквы a", hash(WordKey("a")) == static_cast<std::size_t>(0xaf63dc4c8601ec8cull));
    CHECK("Хеш слова ёж в UTF-8", hash(WordKey("ёж")) == static_cast<std::size_t>(0xd4816a3a97a732c9ull));
}

static void test_HashTable_WordHashCollisions() {
    SUITE("HashTable / Коллизия двух слов");
    HashTable<WordKey, Pages, WordHash> table;
    const WordHash hash;
    CHECK("Лес попадает в корзину 5", hash(WordKey("лес")) % table.GetBucketCount() == 5);
    CHECK("Жук попадает в ту же корзину", hash(WordKey("жук")) % table.GetBucketCount() == 5);

    AlphabeticIndex index(IndexKind::Hash);
    index.Build(MakeLayout("лес ЛЕС лес жук", 14, 7));

    CHECK("В одной корзине хранятся два слова", index.GetCount() == 2);
    const auto* forest = index.Find("ЛЕС!");
    const auto* beetle = index.Find("жук");
    CHECK("Поиск слова лес без учёта регистра", forest && PagesText(*forest) == "1, 2");
    CHECK("Поиск слова жук в той же цепочке", beetle && PagesText(*beetle) == "2");
}

struct CollisionHash {
    std::size_t operator()(int) const noexcept {
        return 0;
    }
};

static void test_HashTable_Collisions() {
    SUITE("HashTable / Remove из цепочки коллизий");
    HashTable<int, int, CollisionHash> table;
    table.Add(1, 10);
    table.Add(2, 20);
    table.Add(3, 30);
    table.Remove(2);
    CHECK("Удаление из середины сохраняет соседей",
          !table.ContainsKey(2) && table.Get(1) == 10 && table.Get(3) == 30);
    table.Remove(3);
    CHECK("Удаление головы сохраняет хвост", table.Get(1) == 10 && table.GetCount() == 1);
    table.Remove(1);
    CHECK("Удаление последнего узла", table.GetCount() == 0);
}

static void test_HashTable_GrowAndShrink() {
    SUITE("HashTable / Рост и сжатие");
    HashTable<int, int> table;
    CHECK("Начальные 8 корзин вмещают 6 записей",
          table.GetBucketCount() == 8 && table.GetCapacity() == 6);
    for (int i = 0; i < 6; ++i)
        table.Add(i, i * 10);
    const int* savedValue = table.Find(5);
    table.Add(5, 500);
    CHECK("Замена значения не увеличивает таблицу", table.GetBucketCount() == 8);
    table.Add(6, 60);
    CHECK("Седьмая запись удваивает число корзин",
          table.GetBucketCount() == 16 && table.GetCapacity() == 12);
    CHECK("Адрес и значение сохранены после роста", table.Find(5) == savedValue && table.Get(5) == 500);

    table.Remove(0);
    table.Remove(1);
    CHECK("При пяти записях таблица не сжимается", table.GetBucketCount() == 16 && table.GetCount() == 5);
    table.Remove(2);
    CHECK("Четыре записи занимают четверть таблицы",
          table.GetBucketCount() == 8 && table.GetCount() == 4);
    CHECK("Сжатие сохраняет адреса и значения",
          table.Find(5) == savedValue && table.Get(3) == 30 && table.Get(6) == 60);
    for (int key : {3, 4, 5, 6})
        table.Remove(key);
    CHECK("Пустая таблица сохраняет исходное число корзин",
          table.GetCount() == 0 && table.GetBucketCount() == 8);

    HashTable<int, int> single(1);
    CHECK("Одна корзина даёт нулевой порог", single.GetCapacity() == 0);
    single.Add(1, 1);
    CHECK("Первая вставка расширяет одну корзину до двух",
          single.GetBucketCount() == 2 && single.Get(1) == 1);
    CHECK_THROWS("Нулевое число корзин", std::invalid_argument, (HashTable<int, int>(0)));
}

struct CheckedValue {
    CheckedValue(int item, bool& throwOnMove)
        : item(item), throwOnMove(&throwOnMove) {
    }

    CheckedValue(CheckedValue&& other)
        : item(other.item), throwOnMove(other.throwOnMove) {
        if (*throwOnMove)
            throw std::runtime_error("Ошибка конструирования узла");
    }

    CheckedValue& operator=(CheckedValue&&) = default;

    int item;
    bool* throwOnMove;
};

static void test_HashTable_FailedInsertionKeepsChain() {
    SUITE("HashTable / Исключение при вставке");
    bool throwOnMove = false;
    HashTable<int, CheckedValue, CollisionHash> table(4);
    for (int i = 0; i < 3; ++i)
        table.Add(i, CheckedValue(i, throwOnMove));
    throwOnMove = true;
    CHECK_THROWS("Исключение при перемещении значения",
          std::runtime_error, table.Add(3, CheckedValue(3, throwOnMove)));
    CHECK("Размер и число корзин не изменились", table.GetCount() == 3 && table.GetBucketCount() == 4);
    CHECK("Все три элемента цепочки доступны",
          table.Get(0).item == 0 && table.Get(1).item == 1 && table.Get(2).item == 2);
    CHECK("Новый ключ не добавлен", !table.ContainsKey(3));
}

void test_HashTable() {
    test_HashTable_WordHashValues();
    test_HashTable_WordHashCollisions();
    test_HashTable_Collisions();
    test_HashTable_GrowAndShrink();
    test_HashTable_FailedInsertionKeepsChain();
}
