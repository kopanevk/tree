#include "Tests.h"
#include "containers/DynamicArray.h"
#include <limits>
#include <memory>
#include <string>
#include <utility>

using Array = DynamicArray<int>;

static void test_Array_Bounds() {
    SUITE("DynamicArray / Создание и границы");
    CHECK("По умолчанию пуст", Array().GetSize() == 0);
    CHECK("Нулевой размер с nullptr", Array(nullptr, 0).GetSize() == 0);
    CHECK_THROWS("Отрицательный размер", std::invalid_argument, Array(-1));
    CHECK_THROWS("Нет исходных данных", std::invalid_argument, Array(nullptr, 1));
    CHECK_THROWS("Доступ к пустому массиву", std::out_of_range, Array().Get(0));
    int data[] = {7, 9};
    Array a(data, 2);
    const Array& view = a;
    CHECK("Конструктор из массива", a.GetSize() == 2 && a.Get(0) == 7 && view[1] == 9);
    a.Set(0, 5);
    a[1] = 4;
    CHECK("Set и operator[]", view[0] == 5 && a.Get(1) == 4 && data[0] == 7);
    CHECK_THROWS("Get(-1)", std::out_of_range, a.Get(-1));
    CHECK_THROWS("Get(size)", std::out_of_range, a.Get(2));
    CHECK_THROWS("Set(-1)", std::out_of_range, a.Set(-1, 0));
    CHECK_THROWS("Set(size)", std::out_of_range, a.Set(2, 0));
    CHECK_THROWS("Запись за границей", std::out_of_range, a[2] = 0);
    CHECK_THROWS("Запись по отрицательному индексу", std::out_of_range, a[-1] = 0);
    CHECK_THROWS("Чтение через const", std::out_of_range, view[-1]);
    CHECK_THROWS("Чтение за границей через const", std::out_of_range, view[2]);
    CHECK("Неудачная запись не меняет данные", a[0] == 5 && a[1] == 4);
}

static void test_Array_ResizeCopyMove() {
    SUITE("DynamicArray / Resize, Swap, копирование и перемещение");
    Array a(2);
    a[0] = 7;
    a[1] = 9;
    a.Resize(4);
    CHECK("Рост сохраняет данные", a.GetSize() == 4 && a[0] == 7 && a[1] == 9);
    CHECK("Новые числа равны нулю", a[2] == 0 && a[3] == 0);
    a.Resize(4);
    CHECK("Прежний размер", a.GetSize() == 4 && a[0] == 7);
    a.Resize(1);
    CHECK("Уменьшение", a.GetSize() == 1 && a[0] == 7);
    CHECK_THROWS("Resize(-1)", std::invalid_argument, a.Resize(-1));
    CHECK("После ошибки данные сохранены", a.GetSize() == 1 && a[0] == 7);
    Array copy(a);
    copy[0] = 1;
    CHECK("Глубокая копия", a[0] == 7);
    copy = a;
    CHECK("Копирующее присваивание", copy[0] == 7);
    Array& same = copy;
    copy = same;
    CHECK("Самоприсваивание", copy[0] == 7);
    copy = std::move(same);
    CHECK("Перемещение в себя", copy[0] == 7);
    Array moved(std::move(copy));
    CHECK("Конструктор перемещения", moved[0] == 7 && copy.GetSize() == 0);
    copy = std::move(moved);
    CHECK("Присваивание перемещением", moved.GetSize() == 0 && copy[0] == 7);
    copy.Swap(moved);
    CHECK("Обмен", copy.GetSize() == 0 && moved[0] == 7);
    moved.Resize(0);
    CHECK("Очистка", moved.GetSize() == 0);
    moved.Resize(1);
    CHECK("Рост из пустого массива", moved.GetSize() == 1 && moved[0] == 0);
    moved.Swap(moved);
    CHECK("Обмен с собой", moved.GetSize() == 1 && moved[0] == 0);
    copy.Resize(1);
    CHECK("Повторное использование после перемещения", copy.GetSize() == 1 && copy[0] == 0);
}

static void test_Array_Append() {
    SUITE("DynamicArray / Append и рост буфера");
    Array a;
    a.Append(7);
    a.Append(a[0]);
    CHECK("Добавление из того же массива", a.GetSize() == 2 && a[0] == 7 && a[1] == 7);
    a.Append(9);
    CHECK_THROWS("Свободная ячейка недоступна", std::out_of_range, a.Get(3));
    const int* first = &a[0];
    a.Append(10);
    CHECK("Использован запас ёмкости", first == &a[0] && a.GetSize() == 4 && a[3] == 10);

    Array moved(std::move(a));
    a.Append(1);
    moved.Resize(2);
    moved.Append(5);
    CHECK("Добавление после перемещения и Resize", a.GetSize() == 1 && a[0] == 1 &&
          moved.GetSize() == 3 && moved[0] == 7 && moved[2] == 5);
    Array copy(moved);
    copy.Append(6);
    CHECK("Добавление в копию", copy.GetSize() == 4 && copy[3] == 6 && moved.GetSize() == 3);

    DynamicArray<std::unique_ptr<int>> pointers;
    pointers.Append(std::make_unique<int>(11));
    pointers.Append(std::make_unique<int>(22));
    CHECK("Рост с перемещаемыми элементами", *pointers[0] == 11 && *pointers[1] == 22);
}

static void test_Array_Iterators() {
    SUITE("DynamicArray / begin и end");
    Array a;
    CHECK("Пустой диапазон", a.begin() == a.end());
    a.Append(3);
    a.Append(1);
    a.Append(2);
    for (int& value : a)
        value *= 2;
    const Array& view = a;
    CHECK("Обход меняет элементы", view[0] == 6 && view[1] == 2 && view[2] == 4);
    CHECK("Диапазон не включает запас ёмкости", view.end() - view.begin() == 3);
    CHECK("Константный диапазон начинается с первого элемента", view.begin() == &view[0]);
}

static void test_Array_Enumerator() {
    SUITE("DynamicArray / GetEnumerator, MoveNext, GetCurrent, Reset");
    int data[] = {8, 3};
    Array a(data, 2);
    std::unique_ptr<IEnumerator<int>> it(a.GetEnumerator());
    CHECK_THROWS("До начала", std::out_of_range, it->GetCurrent());
    CHECK("Первый элемент", it->MoveNext() && it->GetCurrent() == 8);
    CHECK("Второй элемент", it->MoveNext() && it->GetCurrent() == 3);
    CHECK("Конец", !it->MoveNext());
    CHECK_THROWS("После конца", std::out_of_range, it->GetCurrent());
    it->Reset();
    CHECK_THROWS("После Reset", std::out_of_range, it->GetCurrent());
    CHECK("Повторный обход", it->MoveNext() && it->GetCurrent() == 8);
    Array empty;
    it.reset(empty.GetEnumerator());
    CHECK("Пустой массив", !it->MoveNext());
    CHECK_THROWS("Нет текущего элемента", std::out_of_range, it->GetCurrent());
}

static void test_Array_ExtremeIndices() {
    SUITE("DynamicArray / Крайние индексы и один элемент");
    Array empty;
    CHECK_THROWS("Set в пустом массиве", std::out_of_range, empty.Set(0, 7));
    CHECK_THROWS("operator[] в пустом массиве", std::out_of_range, empty[0]);
    Array one(1);
    one.Set(0, 42);
    CHECK("Первый и последний индекс совпадают", one.Get(0) == 42);
    CHECK_THROWS("Индекс INT_MIN", std::out_of_range, one.Get(std::numeric_limits<int>::min()));
    CHECK_THROWS("Индекс INT_MAX", std::out_of_range, one.Set(std::numeric_limits<int>::max(), 7));
    CHECK_THROWS("Размер INT_MIN", std::invalid_argument, one.Resize(std::numeric_limits<int>::min()));
    CHECK("Границы проверены до изменения данных", one.GetSize() == 1 && one[0] == 42);
    std::unique_ptr<IEnumerator<int>> first(one.GetEnumerator());
    std::unique_ptr<IEnumerator<int>> second(one.GetEnumerator());
    CHECK("Первый перечислитель дошёл до элемента", first->MoveNext() && first->GetCurrent() == 42);
    CHECK_THROWS("Второй ещё не начинал обход", std::out_of_range, second->GetCurrent());
    CHECK("Повторный шаг после конца", !first->MoveNext() && !first->MoveNext());
    CHECK("Второй обходит независимо", second->MoveNext() && second->GetCurrent() == 42);
    first->Reset();
    CHECK("Повторный старт после конца", first->MoveNext() && first->GetCurrent() == 42);
}

static void test_Array_Strings() {
    SUITE("DynamicArray / Строки, изменение размера и обмен");
    std::string items[] = {"первая", "", "последняя"};
    DynamicArray<std::string> a(items, 3);
    items[0] = "новая";
    CHECK("Копирование входных строк", a[0] == "первая");
    a.Resize(2);
    CHECK("Пустая строка сохраняется", a.GetSize() == 2 && a[1].empty());
    CHECK_THROWS("Удалённый индекс недоступен", std::out_of_range, a.Get(2));
    a.Resize(3);
    CHECK("Удалённая строка не возвращается при росте", a[2].empty());
    a.Set(2, a.Get(0));
    CHECK("Присваивание из того же массива", a[2] == "первая");
    DynamicArray<std::string> b(1);
    b[0] = "другая";
    a.Swap(b);
    CHECK("Обмен массивов разных размеров", a.GetSize() == 1 && b.GetSize() == 3);
    CHECK("Обмен содержимым", a[0] == "другая" && b[2] == "первая");
    a = b;
    b[0].clear();
    CHECK("Присваивание не связывает строки", a.GetSize() == 3 && a[0] == "первая");
}

struct ArrayItem {
    int number = 0;
    ArrayItem& operator=(const ArrayItem& other) {
        if (other.number < 0)
            throw std::domain_error("Отрицательное значение");
        number = other.number;
        return *this;
    }
};

static void test_Array_CopyFailure() {
    SUITE("DynamicArray / Исключение при копировании второго элемента");
    DynamicArray<ArrayItem> source(2);
    source[0].number = 7;
    source[1].number = -1;
    DynamicArray<ArrayItem> target(1);
    target[0].number = 42;
    CHECK_THROWS("Ошибка в Set", std::domain_error, target.Set(0, source[1]));
    CHECK_THROWS("Ошибка в конструкторе копии", std::domain_error, DynamicArray<ArrayItem>(source));
    CHECK_THROWS("Ошибка при присваивании массива", std::domain_error, target = source);
    CHECK("Старое содержимое получателя сохранено", target.GetSize() == 1 && target[0].number == 42);
    CHECK_THROWS("Ошибка посередине Resize", std::domain_error, source.Resize(4));
    CHECK_THROWS("Ошибка при росте в Append", std::domain_error, source.Append(ArrayItem{9}));
    CHECK("Размер не изменился", source.GetSize() == 2);
    CHECK("Оба исходных значения на месте", source[0].number == 7 && source[1].number == -1);
    source[1].number = 8;
    source.Resize(4);
    CHECK("После исправления Resize работает", source.GetSize() == 4 && source[1].number == 8);
}

static void test_Array_Lifetime() {
    SUITE("DynamicArray / Освобождение ресурсов");
    std::weak_ptr<int> first, last;
    {
        DynamicArray<std::shared_ptr<int>> a(2);
        a[0] = std::make_shared<int>(1);
        a[1] = std::make_shared<int>(2);
        first = a[0];
        last = a[1];
        a.Resize(1);
        CHECK("Сокращение освобождает удалённый элемент", last.expired());
        CHECK("Первый элемент остался у массива", first.use_count() == 1);
        auto b = std::move(a);
        CHECK("Перемещение не добавляет владельца", first.use_count() == 1 && b.GetSize() == 1);
    }
    CHECK("Деструктор освободил последний элемент", first.expired());
}

void test_DynamicArray() {
    test_Array_Bounds();
    test_Array_ResizeCopyMove();
    test_Array_Append();
    test_Array_Iterators();
    test_Array_Enumerator();
    test_Array_ExtremeIndices();
    test_Array_Strings();
    test_Array_CopyFailure();
    test_Array_Lifetime();
}
