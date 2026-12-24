#include "Tests.h"
#include "../src/text/TextLayout.h"
#include <limits>

static bool emptyLayout(const char* text) {
    const auto layout = MakeLayout(text, 16, 7);
    return layout.pageCount == 0 && layout.lines.GetSize() == 0 && layout.words.GetSize() == 0;
}

static void test_TextLayout_Empty() {
    SUITE("TextLayout / Пустой текст");
    CHECK("Пустая строка", emptyLayout(""));
    CHECK("Пробелы, табуляция и переводы строк", emptyLayout(" \t\r\n\n "));
    CHECK("BOM и неразрывный пробел", emptyLayout("\xef\xbb\xbf \xc2\xa0"));
}

static void test_TextLayout_Bounds() {
    SUITE("TextLayout / Размеры страницы и строки");
    CHECK_THROWS("Нулевая страница", std::invalid_argument, MakeLayout("a", 0, 1));
    CHECK_THROWS("На первой странице нет места", std::invalid_argument, MakeLayout("a", 1, 1));
    CHECK_THROWS("Нулевая ширина строки", std::invalid_argument, MakeLayout("a", 10, 0));
    CHECK_THROWS("Строка длиннее первой страницы", std::invalid_argument, MakeLayout("a", 9, 5));
    CHECK("Минимальная допустимая страница", MakeLayout("a", 2, 1).pageCount == 1);
}

static void test_TextLayout_MakeLayout() {
    SUITE("TextLayout / Разбиение на строки и страницы");
    const auto layout = MakeLayout("Кот кит кот кот дом кит", 16, 7);
    CHECK("Две страницы", layout.pageCount == 2);
    CHECK("Три строки", layout.lines.GetSize() == 3);
    CHECK("Шесть вхождений слов", layout.words.GetSize() == 6);
    if (layout.lines.GetSize() != 3 || layout.words.GetSize() != 6)
        return;
    CHECK("Первая строка", layout.lines[0].text == "Кот кит" && layout.lines[0].page == 1);
    CHECK("Переход на вторую страницу", layout.lines[1].text == "кот кот" && layout.lines[1].page == 2);
    CHECK("Последняя строка", layout.lines[2].text == "дом кит" && layout.lines[2].page == 2);

    const PageNumber expected[] = {1, 1, 2, 2, 2, 2};
    bool correct = true;
    for (int i = 0; i < layout.words.GetSize(); ++i) {
        const auto& word = layout.words[i];
        if (word.firstPage != expected[i] || word.lastPage != expected[i])
            correct = false;
    }
    CHECK("Каждое слово целиком на своей странице", correct);
}

static bool separatesPages(const char* text) {
    const auto layout = MakeLayout(text, 8, 2);
    return layout.pageCount == 2 && layout.lines.GetSize() == 2 &&
           layout.lines[0].text == "aa" && layout.lines[0].page == 1 &&
           layout.lines[1].text == "bb" && layout.lines[1].page == 2;
}

static void test_TextLayout_Separators() {
    SUITE("TextLayout / Разделители на стыках строк");
    CHECK("Пробел между словами", separatesPages("aa bb"));
    CHECK("Перевод строки LF", separatesPages("aa\nbb"));
    CHECK("Перевод строки CRLF", separatesPages("aa\r\nbb"));
    CHECK("Несколько разных разделителей", separatesPages("  aa\t \xc2\xa0" "bb "));
    const auto layout = MakeLayout("aa\nbb\ncc", 10, 3);
    CHECK("Три строки после разбиения", layout.lines.GetSize() == 3);
    if (layout.lines.GetSize() != 3)
        return;
    CHECK("Две строки помещаются вместе", layout.lines[0].page == 1 && layout.lines[1].page == 1);
    CHECK("Третья строка переходит на новую страницу", layout.lines[2].page == 2);
}

static void test_TextLayout_PageCapacity() {
    SUITE("TextLayout / PageCapacity");
    CHECK("Первая страница вмещает половину", PageCapacity(1, 7) == 3);
    CHECK("Десятая страница вмещает три четверти", PageCapacity(10, 7) == 5);
    CHECK("Обычная страница после десятой", PageCapacity(11, 7) == 7);
    const auto largest = std::numeric_limits<std::size_t>::max();
    CHECK("Расчёт без переполнения", PageCapacity(20, largest) == largest - largest / 4 - 1);

    const std::size_t wordsPerPage[] = {2, 4, 4, 4, 4, 4, 4, 4, 4, 3,
                                        4, 4, 4, 4, 4, 4, 4, 4, 4, 3, 1};
    std::string text;
    for (auto number : wordsPerPage)
        for (std::size_t i = 0; i < number; ++i)
            text += "a\n";
    const auto layout = MakeLayout(text, 8, 1);
    CHECK("После двадцатой страницы остаётся ещё одно слово", layout.pageCount == 21);
    int line = 0;
    PageNumber page = 1;
    bool correct = true;
    for (auto number : wordsPerPage) {
        for (std::size_t i = 0; i < number; ++i, ++line)
            if (line >= layout.lines.GetSize() || layout.lines[line].page != page)
                correct = false;
        ++page;
    }
    CHECK("Разметка учитывает лимиты первой, десятой и двадцатой страниц", correct);
    CHECK("Все строки учтены", line == layout.lines.GetSize());
}

static void test_TextLayout_LongWords() {
    SUITE("TextLayout / Перенос длинного слова");
    const auto layout = MakeLayout("крокодил", 8, 4);
    CHECK("Две строки на двух страницах", layout.pageCount == 2 && layout.lines.GetSize() == 2);
    if (layout.lines.GetSize() == 2) {
        CHECK("Начало слова", layout.lines[0].text == "крок" && layout.lines[0].page == 1);
        CHECK("Продолжение слова", layout.lines[1].text == "одил" && layout.lines[1].page == 2);
    }
    CHECK("Сохранено целое слово", layout.words.GetSize() == 1 && layout.words[0].word == "крокодил");
    CHECK("Слово занимает обе страницы", layout.words.GetSize() == 1 &&
          layout.words[0].firstPage == 1 && layout.words[0].lastPage == 2);

    const auto narrow = MakeLayout("абвгде", 4, 1);
    CHECK("По одному символу на строке", narrow.pageCount == 2 && narrow.lines.GetSize() == 6);
    CHECK("Переносы при ширине один", narrow.lines.GetSize() == 6 &&
          narrow.lines[1].page == 1 && narrow.lines[5].page == 2);
    CHECK("Шесть букв остались одним словом", narrow.words.GetSize() == 1);
}

static void test_TextLayout_Utf8() {
    SUITE("TextLayout / UTF-8");
    CHECK("Длина в символах", TextLength("aё📖") == 3);
    const auto layout = MakeLayout("\xef\xbb\xbf" "a📖 ё", 4, 2);
    CHECK("BOM пропущен, эмодзи сохранён", layout.lines.GetSize() != 0 && layout.lines[0].text == "a📖");
    CHECK("Буква ё во второй строке", layout.lines.GetSize() >= 2 && layout.lines[1].text == "ё");
    CHECK_THROWS("Оборванный символ", std::invalid_argument, MakeLayout("\xc3", 16, 7));
    CHECK_THROWS("Избыточное кодирование", std::invalid_argument, MakeLayout("\xf0\x80\x80\x80", 16, 7));
    CHECK_THROWS("Суррогат Unicode", std::invalid_argument, TextLength("\xed\xa0\x80"));
}

void test_TextLayout() {
    test_TextLayout_Empty();
    test_TextLayout_Bounds();
    test_TextLayout_MakeLayout();
    test_TextLayout_Separators();
    test_TextLayout_PageCapacity();
    test_TextLayout_LongWords();
    test_TextLayout_Utf8();
}
