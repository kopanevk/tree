#include "Tests.h"
#include "../lib/library/Library.h"

void test_Library() {
    SUITE("Book / Изменение текста и настроек");
    Book book("Рассказ", "Лес", {16, 7, IndexKind::Hash});
    book.SetText("Кот кит кот кот дом кит");
    CHECK("Замена текста сохраняет название и настройки",
          book.GetTitle() == "Рассказ" && book.GetOptions().kind == IndexKind::Hash &&
          book.GetOptions().pageSize == 16 && book.GetOptions().lineWidth == 7);
    CHECK("Новая разметка соответствует тексту",
          book.GetLayout().pageCount == 2 && book.GetLayout().words.GetSize() == 6);
    const Pages* pages = book.GetIndex().Find("кот");
    CHECK("В указателе остались только слова нового текста",
          pages && PagesText(*pages) == "1, 2" && !book.GetIndex().Find("лес"));
    CHECK_THROWS("Книга отклоняет неверный UTF-8", std::invalid_argument, book.SetText("\xc3"));
    CHECK("После ошибки сохранились текст, страницы и указатель",
          book.GetText() == "Кот кит кот кот дом кит" && book.GetLayout().pageCount == 2 &&
          book.GetIndex().Find("кот") == pages);

    const auto* lines = book.GetLayout().lines.begin();
    book.SetOptions({16, 7, IndexKind::Tree});
    pages = book.GetIndex().Find("кот");
    CHECK("Переход на AVL сохраняет разметку и результаты",
          book.GetOptions().kind == IndexKind::Tree && book.GetLayout().lines.begin() == lines &&
          pages && PagesText(*pages) == "1, 2");
    book.SetOptions(book.GetOptions());
    CHECK("Одинаковые настройки сохраняют указатель", book.GetIndex().Find("кот") == pages);
    book.SetOptions({80, 30, IndexKind::Hash});
    pages = book.GetIndex().Find("кот");
    CHECK("Новый размер страницы меняет и разметку, и список страниц",
          book.GetLayout().pageCount == 1 && pages && PagesText(*pages) == "1");
    CHECK_THROWS("Книга отклоняет неизвестную структуру", std::invalid_argument,
                 book.SetOptions({16, 7, static_cast<IndexKind>(99)}));
    CHECK("При ошибке смены структуры остаются прежние настройки и данные",
          book.GetOptions().kind == IndexKind::Hash && book.GetOptions().pageSize == 80 &&
          book.GetLayout().pageCount == 1 && book.GetIndex().Find("кот") == pages);
    book.SetText("");
    CHECK("Очистка текста убирает страницы и слова",
          book.GetText().empty() && book.GetLayout().pageCount == 0 && book.GetIndex().GetCount() == 0);

    SUITE("Library / Пустая библиотека и неверные запросы");
    Library library;
    const Library& view = library;
    CHECK("При создании нет книг", view.GetCount() == 0);
    CHECK("Поиск по пустой библиотеке", view.Find(WordKey("кот")).GetSize() == 0);
    CHECK_THROWS("Запрос из знаков препинания", std::invalid_argument, view.Find(WordKey("...")));
    CHECK_THROWS("Книга с отрицательным индексом", std::out_of_range, library.GetBook(-1));
    CHECK_THROWS("Книга за границей массива", std::out_of_range, view.GetBook(0));

    SUITE("Library / Книги с разными указателями и разметкой");
    const int first = library.AddBook(Book("Книга", "Кот кит кот кот дом кит", {16, 7, IndexKind::Tree}));
    library.AddBook(Book("Пустая", ""));
    library.AddBook(Book("Другая", "Дом и сад"));
    const int last = library.AddBook(Book("Книга", "Мой кот кот!", {40, 10, IndexKind::Hash}));
    CHECK("Номера книг соответствуют порядку добавления", first == 0 && last == 3 && view.GetCount() == 4);
    CHECK("У пустой книги нет страниц", view.GetBook(1).GetLayout().pageCount == 0);
    CHECK("Первая книга сохранила разметку", view.GetBook(first).GetLayout().pageCount == 2);
    CHECK("Последняя книга использует хеш-таблицу", view.GetBook(last).GetOptions().kind == IndexKind::Hash);
    CHECK("Нет совпадений", view.Find(WordKey("сова")).GetSize() == 0);
    const DynamicArray<Library::SearchResult> found = view.Find(WordKey("«КОТ!»"));
    CHECK("Выданы только книги с искомым словом", found.GetSize() == 2);
    if (found.GetSize() == 2) {
        CHECK("Книги с одним названием различаются по номеру",
              found[0].title == "Книга" && found[1].title == "Книга" &&
              found[0].bookIndex == first && found[1].bookIndex == last);
        CHECK("Номера страниц относятся к своей книге и не повторяются",
              PagesText(found[0].pages) == "1, 2" && PagesText(found[1].pages) == "1");
    }

    SUITE("Library / Перестроение и рост библиотеки");
    CHECK_THROWS("Неверная ширина строки", std::invalid_argument,
                 library.GetBook(first).SetOptions({8, 10}));
    CHECK("Неудачная замена сохранила указатель", view.GetBook(first).GetIndex().Find("кот") != nullptr);
    library.GetBook(first).SetText("Сад");
    CHECK("Старое слово исчезло только из обновлённой книги", view.Find(WordKey("кот")).GetSize() == 1);
    CHECK("Новое слово найдено в двух книгах", view.Find(WordKey("сад")).GetSize() == 2);
    if (found.GetSize() == 2)
        CHECK("Предыдущий результат не зависит от книги", PagesText(found[0].pages) == "1, 2");
    for (int i = 0; i < 100; ++i)
        library.AddBook(Book("Рассказ", "Ёж ёж ЁЖ"));
    CHECK("Массив вырос без потери старых книг", view.GetCount() == 104 && view.GetBook(last).GetIndex().Find("кот"));
    CHECK("Каждая из ста книг найдена один раз", view.Find(WordKey("ёж")).GetSize() == 100);
    CHECK("Е и ё различаются в общем поиске", view.Find(WordKey("еж")).GetSize() == 0);
}
