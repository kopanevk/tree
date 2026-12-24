# ЛР № 2. Алфавитный указатель

Программа разбивает текст на строки и страницы и строит указатель «слово → номера страниц» на AVL-дереве или хеш-таблице с цепочками. Раскладку, поиск и сравнение структур можно открыть в окне или в консоли.

[Техническое задание и дизайн](DESIGN.md) · [Методичка](ЛР-2.pdf) · [Референс ЛР-2](https://github.com/ArianVangle/informatics-labs/tree/276da09d39109a3aeff6afeaadd219dbbffce3de/lab2)

## Класс AlphabeticIndex

[`AlphabeticIndex`](lib/index/AlphabeticIndex.h) хранит словарь и собирает для каждого слова список страниц без повторов. При создании выбери `IndexKind::Tree` для AVL-дерева или `IndexKind::Hash` для хеш-таблицы.

~~~cpp
AlphabeticIndex index(IndexKind::Tree);
index.Build(MakeLayout("Кот кит кот кот дом кит", 16, 7));

if (const Pages* pages = index.Find("КОТ!"))
    std::cout << PagesText(*pages);  // 1, 2
~~~

`GetCount()` возвращает число разных слов. `GetSortedEntries()` возвращает `DynamicArray<const KeyValue*>` с адресами записей в алфавитном порядке. Записи и списки страниц принадлежат указателю. Для другого текста создай новый объект.

## Запуск

Нужны C++20, GNU Make и Python 3 для сценариев проверки. Команды выполняются из папки `lr2`. Рядом должна находиться папка [lr1](../lr1).

~~~sh
make                  # build/app и build/tests
make run              # интерактивная консоль
make gui              # окно wxWidgets, сборка в build/gui
make test             # заголовки, C++-тесты и сценарии консоли
./build/app tests     # C++-тесты из приложения
~~~

Для ручной проверки задай пунктом 4 страницу 16 и строку 7, затем введи пунктом 1 текст «Кот кит кот кот дом кит». Пустая строка завершает ввод. Пункт 7 показывает раскладку, пункт 8 — указатель. Пункт 5 переключает AVL и хеш-таблицу, пункт 9 ищет слово, пункт 10 сравнивает оба результата.

Ожидаемый указатель в этом примере — `дом → 2`, `кит → 1, 2`, `кот → 1, 2`.

Для оконного режима нужен wxWidgets с `wx-config`. На macOS он доступен через `brew install wxwidgets`. В окне слева можно ввести, загрузить или сгенерировать текст, задать размеры и выбрать структуру. Нажми «Построить», чтобы увидеть страницы в средней панели и алфавитный указатель с поиском справа. Вкладка «Сравнение» показывает замеры на введённом тексте, запускает быстрый прогон в `build/results-quick-gui.csv` и открывает сохранённый график полного прогона.

## Где искать тесты

В [Tests.cpp](tests/Tests.cpp) вызываются четыре группы проверок. В консоли их запускает пункт 11. Каждая проверка выводит название и результат, а при ошибке ещё и выражение, файл и номер строки.

| Что проверяется | Файл |
|---|---|
| Строки, страницы и UTF-8 | [TextLayoutTests.cpp](tests/TextLayoutTests.cpp) |
| Построение указателя, поиск и порядок слов | [AlphabeticIndexTests.cpp](tests/AlphabeticIndexTests.cpp) |
| Общие операции обоих словарей и обход записей | [DictionaryTests.cpp](tests/DictionaryTests.cpp) |
| Коллизии, изменение размера таблицы и ошибки вставки | [HashTableTests.cpp](tests/HashTableTests.cpp) |

## Проверки памяти на macOS

~~~sh
make asan             # ASan и UBSan, включая консольные сценарии
make ubsan            # отдельно UBSan
make leaks            # поиск утечек запуска C++-тестов
make leaks-console    # поиск утечек своего сценария после выхода из консоли
~~~

Для ASan Make автоматически выбирает Homebrew LLVM 22 при наличии. Компилятор можно задать через `ASAN_CXX`. При ошибке `Couldn't get task port` у macOS `leaks` запусти соответствующую цель в обычном Terminal.

## Замеры и график

[Полные замеры CSV](results/results.csv) · [График](results/time.png)

Сохранённые результаты получены до перехода на общее дерево из ЛР1. Для обновления запусти `make bench` и `make plot`.

~~~sh
make bench-quick       # 1 000–100 000 слов, build/results-quick.csv
make bench             # 1 000–5 000 000 слов, results/results.csv
~~~

В CSV записываются медианы трёх повторов для каждого размера, порядка входа и структуры. Замер поиска включает получение списка страниц по каждому нормализованному вхождению слова. Раскладка и запросы готовятся перед замером. CSV сохраняется после проверки, что обе структуры дали одинаковый указатель.

~~~sh
python3 -m venv build/plot-venv
build/plot-venv/bin/python -m pip install -r scripts/requirements.txt
make plot PLOT_PYTHON=build/plot-venv/bin/python
~~~

Для быстрого CSV можно указать свои пути через `make plot RESULTS=build/results-quick.csv PLOT=build/time-quick.png PLOT_PYTHON=build/plot-venv/bin/python`.

## Файлы

- `lib/dictionaries/` — `Dictionary` и `HashTable`.
- `lib/index/` — построение и алфавитная выдача указателя. Для каждого слова словарь хранит `DynamicArray<PageNumber>` из ЛР1.
- `lib/interfaces/` — `IDictionary` с методом `GetEnumerator()` для обхода записей.
- [../lr1/lib](../lr1/lib) — общие `AVLTree`, `DynamicArray`, `IEnumerator` и `KeyValue`.
- `src/main.cpp` — точка входа.
- `src/text/` — обработка UTF‑8 и разбиение текста на строки и страницы.
- `src/benchmark/` — генерация данных, сравнение структур и экспорт CSV.
- `src/ui/` — консоль, окно wxWidgets и общие функции ввода и построения сеанса.
- `tests/` содержит проверки раскладки, указателя и словарей, а также сценарии консоли.
- `scripts/plot.py` строит графики по CSV.
