#include "Tests.h"
#include "../lib/index/AlphabeticIndex.h"
#include "../src/benchmark/Benchmark.h"
#include <algorithm>
#include <limits>
#include <utility>

static void test_AlphabeticIndex_ExpectedIndex(IndexKind kind) {
    const auto layout = MakeLayout("Кот кит кот кот дом кит", 16, 7);
    AlphabeticIndex index(kind);
    index.Build(layout);
    const auto sorted = index.GetSortedEntries();
    CHECK("Три разных слова", sorted.GetSize() == 3);
    if (sorted.GetSize() != 3)
        return;
    CHECK("Дом встречается на второй странице",
          sorted[0]->key.Text() == "дом" && PagesText(sorted[0]->value) == "2");
    CHECK("Кит встречается на обеих страницах",
          sorted[1]->key.Text() == "кит" && PagesText(sorted[1]->value) == "1, 2");
    CHECK("Повторы слова кот на одной странице не дублируют номер",
          sorted[2]->key.Text() == "кот" && PagesText(sorted[2]->value) == "1, 2");
    CHECK("Find игнорирует регистр и знаки по краям", index.Find("  «КОТ!»  ") == &sorted[2]->value);
    CHECK("Поиск по WordKey и строке даёт один список", index.Find(WordKey("кот")) == index.Find("КОТ"));
    CHECK("Запрос из знаков препинания", index.Find(" ... ") == nullptr);
    CHECK("Отсутствующее слово", index.Find(WordKey("лиса")) == nullptr);
}

static void test_AlphabeticIndex_WholeWordOnSeveralPages(IndexKind kind) {
    const auto layout = MakeLayout("«АБВГДЕЖ»", 4, 2);
    AlphabeticIndex index(kind);
    index.Build(layout);
    CHECK("Переносы не разбивают ключ", index.GetCount() == 1);
    const Pages* pages = index.Find("абвгдеж");
    CHECK("Одно слово занимает три страницы", pages && PagesText(*pages) == "1, 2, 3");
}

static void test_AlphabeticIndex_ManyPages(IndexKind kind) {
    Layout layout;
    layout.pageCount = 1025;
    layout.words.Append({"кот", 1, 512});
    layout.words.Append({"КОТ", 512, 512});
    layout.words.Append({"кот!", 512, 1025});
    AlphabeticIndex index(kind);
    index.Build(layout);
    const Pages* pages = index.Find("кот");
    CHECK("Для слова сохранены 1025 страниц", index.GetCount() == 1 && pages && pages->GetSize() == 1025);
    if (!pages)
        return;
    bool correct = true;
    for (int i = 0; i < pages->GetSize(); ++i)
        if ((*pages)[i] != static_cast<PageNumber>(i + 1))
            correct = false;
    CHECK("Страницы идут по порядку без пропусков и дублей", correct);
}

static void test_AlphabeticIndex_Normalize() {
    SUITE("AlphabeticIndex / Нормализация");
    CHECK("Пробелы, кавычки и восклицательный знак", NormalizeWord("  «КОТ!»  ") == "кот");
    CHECK("Дефис внутри слова сохраняется", NormalizeWord("Hello-World,") == "hello-world");
    CHECK("Заглавная Ё переходит в ё", NormalizeWord("ЁЖ") == "ёж");
    CHECK("Знаки препинания без букв", NormalizeWord("«—…»").empty());
    CHECK("Регистр не меняет хеш", WordHash{}(WordKey("ЁЖ")) == WordHash{}(WordKey("ёж")));
}

static void test_AlphabeticIndex_Sort(IndexKind kind) {
    const auto layout = MakeLayout("Ж Ё ед Е", 40, 20);
    AlphabeticIndex index(kind);
    index.Build(layout);
    const auto entries = index.GetSortedEntries();
    CHECK("Четыре разных слова", entries.GetSize() == 4);
    if (entries.GetSize() != 4)
        return;
    CHECK("Е идёт первой", entries[0]->key.Text() == "е");
    CHECK("Короткий ключ идёт перед своим продолжением", entries[1]->key.Text() == "ед");
    CHECK("Ё идёт после Е", entries[2]->key.Text() == "ё");
    CHECK("Ж идёт после Ё", entries[3]->key.Text() == "ж");
}

static void test_AlphabeticIndex_EmptyIndexAndRebuild(IndexKind kind) {
    const auto words = MakeLayout("one", 16, 7);
    AlphabeticIndex index(kind);
    CHECK("Новый указатель пуст", index.GetCount() == 0 && index.GetSortedEntries().GetSize() == 0);
    CHECK("Поиск до построения", index.Find("one") == nullptr);
    index.Build(MakeLayout(" ... — ", 16, 7));
    CHECK("Текст без слов даёт пустой указатель",
          index.GetCount() == 0 && index.GetSortedEntries().GetSize() == 0);
    index.Build(words);
    CHECK_THROWS("Повторное построение непустого указателя", std::invalid_argument, index.Build(words));
    CHECK("Ошибка построения сохраняет прежние слова",
          index.GetCount() == 1 && index.Find("one") != nullptr);
}

static void test_AlphabeticIndex_InvalidLayoutAndRetry(IndexKind kind) {
    const auto layout = MakeLayout("aa\nbb", 8, 2);
    auto invalid = layout;
    std::swap(invalid.words[0], invalid.words[1]);
    AlphabeticIndex index(kind);
    CHECK_THROWS("Нарушен порядок страниц", std::invalid_argument, index.Build(invalid));
    CHECK("После ошибки нет частичного результата", index.GetCount() == 0 && index.Find("bb") == nullptr);
    index.Build(layout);
    CHECK("Повторная попытка с правильной раскладкой",
          index.GetCount() == 2 && index.Find("bb") != nullptr);
}

static void test_AlphabeticIndex_CompareValuesToo() {
    SUITE("AlphabeticIndex / Сравнение указателей");
    const auto empty = CompareIndexes(MakeLayout("", 16, 7));
    CHECK("Оба словаря пусты для пустого текста",
          empty.same && empty.uniqueWords == 0 && empty.queries == 0);

    AlphabeticIndex tree(IndexKind::Tree);
    AlphabeticIndex hash(IndexKind::Hash);
    Layout layout;
    layout.pageCount = 2;
    layout.words.Append({"a", 1, 1});
    tree.Build(layout);
    layout.words[0] = {"a", 2, 2};
    hash.Build(layout);
    CHECK("Один ключ с разными страницами даёт разные указатели",
          !SameEntries(tree.GetSortedEntries(), hash.GetSortedEntries()));
}

static void test_AlphabeticIndex_GeneratedInput() {
    SUITE("AlphabeticIndex / Генерация текста и сравнение словарей");
    const auto words = GenerateWords(5000, 700, 2, 8, 7);
    CHECK("Повторный запуск с тем же seed даёт те же слова", std::ranges::equal(words, GenerateWords(5000, 700, 2, 8, 7)));
    const auto layout = MakeLayout(JoinWords(words, 12), 300, 40);
    const Comparison result = CompareIndexes(layout);
    CHECK("Оба словаря совпадают на 5000 запросах",
          result.same && result.queries == 5000 && result.uniqueWords > 0);
    const auto tooMany = static_cast<std::size_t>(std::numeric_limits<int>::max()) + 1;
    CHECK_THROWS("Слишком много слов", std::length_error, GenerateWords(tooMany, 1, 1, 1, 7));
    CHECK_THROWS("Слишком большой словарь", std::length_error, GenerateWords(1, tooMany, 1, 1, 7));
    CHECK_THROWS("Пустой словарь генератора", std::invalid_argument, GenerateWords(5, 0, 1, 1, 7));
    CHECK_THROWS("Минимальная длина больше максимальной",
          std::invalid_argument, GenerateWords(5, 5, 2, 1, 7));
    CHECK_THROWS("Нулевое число слов в строке", std::invalid_argument, JoinWords(words, 0));
}

void test_AlphabeticIndex() {
    test_AlphabeticIndex_Normalize();
    SUITE("AlphabeticIndex / Выбор словаря");
    CHECK_THROWS("Неизвестный вид словаря",
          std::invalid_argument, AlphabeticIndex(static_cast<IndexKind>(99)));
    for (auto kind : {IndexKind::Tree, IndexKind::Hash}) {
        SUITE(kind == IndexKind::Tree ? "AlphabeticIndex / Dictionary" : "AlphabeticIndex / HashTable");
        test_AlphabeticIndex_ExpectedIndex(kind);
        test_AlphabeticIndex_Sort(kind);
        test_AlphabeticIndex_WholeWordOnSeveralPages(kind);
        test_AlphabeticIndex_ManyPages(kind);
        test_AlphabeticIndex_EmptyIndexAndRebuild(kind);
        test_AlphabeticIndex_InvalidLayoutAndRetry(kind);
    }
    test_AlphabeticIndex_CompareValuesToo();
    test_AlphabeticIndex_GeneratedInput();
}
