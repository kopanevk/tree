#include "TreeDiagram.h"
#include "set/Set.h"
#include "tree/AVLTree.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>

using Tree = AVLTree<int, int>;
using IntSet = Set<int>;
constexpr int MaxGenerated = 100000;
constexpr std::size_t PreviewCount = 30;

struct EndOfInput {};

std::string_view Trim(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())))
        text.remove_prefix(1);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())))
        text.remove_suffix(1);
    return text;
}

template <class T>
T ReadNumber(std::string_view text) {
    text = Trim(text);
    if (!text.empty() && text.front() == '+') {
        text.remove_prefix(1);
        if (text.empty() || text.front() < '0' || text.front() > '9')
            throw std::invalid_argument("Ожидалось целое число");
    }
    if (text.empty())
        throw std::invalid_argument("Ожидалось целое число");

    T value{};
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::invalid_argument("Некорректное целое число: " + std::string(text));
    return value;
}

DynamicArray<int> ReadNumbers(const std::string& line) {
    std::istringstream input(line);
    int count = 0;
    std::string token;
    while (input >> token) {
        if (count == std::numeric_limits<int>::max())
            throw std::length_error("Слишком много записей");
        ++count;
    }

    input.clear();
    input.seekg(0);
    DynamicArray<int> items(count);
    for (int i = 0; i < count; ++i) {
        input >> token;
        items[i] = ReadNumber<int>(token);
    }
    return items;
}

int InsertKeys(Tree& tree, const DynamicArray<int>& keys) {
    int inserted = 0;
    for (int i = 0; i < keys.GetSize(); ++i)
        inserted += tree.Insert(keys[i], keys[i]);
    return inserted;
}

std::string ReadLine(const char* prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line))
        throw EndOfInput{};
    return line;
}

int ReadInt(const char* prompt) {
    return ReadNumber<int>(ReadLine(prompt));
}

Tree ReadTree() {
    Tree other;
    InsertKeys(other, ReadNumbers(ReadLine("Ключи второго дерева в порядке вставки> ")));
    return other;
}

void InsertValues(Tree& tree) {
    auto keys = ReadNumbers(ReadLine("Числа через пробел (значение равно ключу)> "));
    int count = keys.GetSize();
    if (count == 0)
        throw std::invalid_argument("Введите хотя бы одно число");

    int inserted = InsertKeys(tree, keys);
    std::cout << "Добавлено: " << inserted << ", дубликатов: " << count - inserted << '\n';
}

void InsertEntry(Tree& tree) {
    int key = ReadInt("Ключ> ");
    int value = ReadInt("Значение> ");
    std::cout << (tree.Insert(key, value) ? "Запись добавлена\n" : "Ключ уже существует\n");
}

void FindValue(const Tree& tree) {
    const int* value = tree.Find(ReadInt("Ключ> "));
    if (value != nullptr)
        std::cout << "Найдено значение: " << *value << '\n';
    else
        std::cout << "Не найден\n";
}

void Generate(Tree& tree) {
    int count = ReadInt("Количество [0–100000]> ");
    int lower = ReadInt("Минимум> ");
    int upper = ReadInt("Максимум> ");
    auto seed = ReadNumber<std::uint32_t>(ReadLine("Начальное значение генератора> "));

    std::int64_t range = static_cast<std::int64_t>(upper) - lower + 1;
    if (count < 0 || count > MaxGenerated || range <= 0 || count > range)
        throw std::invalid_argument("Количество должно помещаться в заданный диапазон и лимит");

    std::mt19937 generator(seed);
    std::unordered_set<int> chosen;
    chosen.reserve(static_cast<std::size_t>(count));
    DynamicArray<int> values(count);
    for (int i = 0; i < count; ++i) {
        std::int64_t end = range - count + i;
        std::uniform_int_distribution<std::int64_t> draw(0, end);
        int value = static_cast<int>(lower + draw(generator));
        if (!chosen.insert(value).second) {
            value = static_cast<int>(lower + end);
            chosen.insert(value);
        }
        values[i] = value;
    }
    if (count > 1) {
        int* first = &values[0];
        std::shuffle(first, first + count, generator);
    }

    Tree generated;
    InsertKeys(generated, values);
    tree = std::move(generated);
    std::cout << "Дерево сгенерировано. Начальное значение: " << seed << '\n';
}

void PrintEntries(const char* label, const Tree& tree, std::size_t limit = std::numeric_limits<std::size_t>::max()) {
    std::cout << label << ':';
    if (tree.GetCount() == 0) {
        std::cout << " пусто\n";
        return;
    }
    auto enumerator = tree.GetEnumerator();
    std::size_t index = 0;
    while (index < limit && enumerator->MoveNext()) {
        const auto& entry = enumerator->GetCurrent();
        std::cout << ' ' << entry.key << '=' << entry.value;
        ++index;
    }
    if (index < tree.GetCount())
        std::cout << " …";
    std::cout << '\n';
}

void PrintSet(const char* label, const IntSet& values) {
    std::cout << label << ':';
    if (values.GetCount() == 0)
        std::cout << " пусто";
    values.ForEach([&](int value) { std::cout << ' ' << value; });
    std::cout << '\n';
}

void ExtractSubtree(const Tree& tree) {
    Tree branch = tree.GetSubtree(ReadInt("Ключ корня ветви> "));
    PrintEntries("Поддерево", branch);
}

void PrintMap(const Tree& tree) {
    Tree mapped = tree.Map([](const Tree::KeyValue& entry) {
        if (entry.value == std::numeric_limits<int>::min())
            throw std::overflow_error("Смена знака выходит за диапазон int");
        return Tree::KeyValue{entry.key, -entry.value};
    });
    PrintEntries("Map", mapped);
}

void PrintWhere(const Tree& tree) {
    int lower = ReadInt("Оставить записи со значением не меньше> ");
    Tree filtered = tree.Where([=](const Tree::KeyValue& entry) { return entry.value >= lower; });
    PrintEntries("Where", filtered);
}

void PrintReduce(const Tree& tree) {
    auto sum = tree.Reduce([](const Tree::KeyValue& entry, std::int64_t total) {
        return total + entry.value;
    }, std::int64_t{0});
    std::cout << "Сумма: " << sum << '\n';
}

void CompareAndMerge(const Tree& tree) {
    Tree other = ReadTree();
    std::cout << (tree == other ? "Ключи совпадают\n" : "Ключи различаются\n");
    PrintEntries("Слияние", tree + other);
}

void treeMenu(Tree& tree) {
    while (true) {
        std::cout << "\n=== AVL-дерево ===\n"
                  << "Узлов: " << tree.GetCount() << ", высота: " << tree.GetHeight() << '\n'
                  << " 1. Добавить запись       8. Reduce — сумма значений\n"
                     " 2. Удалить по ключу      9. Извлечь поддерево\n"
                     " 3. Найти по ключу       10. Проверить вхождение поддерева\n"
                     " 4. Показать схему       11. Сравнить и объединить деревья\n"
                     " 5. Обход ЛКП            12. Сгенерировать дерево\n"
                     " 6. Map — сменить знак   13. Очистить дерево\n"
                     " 7. Where — порог        14. Добавить числа списком\n"
                     " 0. Назад\n";
        try {
            switch (ReadInt("Выбор> ")) {
                case 0: return;
                case 1: InsertEntry(tree); break;
                case 2:
                    std::cout << (tree.Remove(ReadInt("Ключ> ")) ? "Удалён\n" : "Не найден\n");
                    break;
                case 3: FindValue(tree); break;
                case 4:
                    std::cout << "Дерево:\n";
                    WriteTreeDiagram(std::cout, tree);
                    break;
                case 5: PrintEntries("Обход", tree, PreviewCount); break;
                case 6: PrintMap(tree); break;
                case 7: PrintWhere(tree); break;
                case 8: PrintReduce(tree); break;
                case 9: ExtractSubtree(tree); break;
                case 10:
                    std::cout << (tree.ContainsSubtree(ReadTree()) ? "Поддерево найдено\n" : "Поддерево не найдено\n");
                    break;
                case 11: CompareAndMerge(tree); break;
                case 12: Generate(tree); break;
                case 13:
                    tree = Tree();
                    std::cout << "Дерево очищено\n";
                    break;
                case 14: InsertValues(tree); break;
                default: std::cout << "Ошибка: выберите пункт от 0 до 14\n";
            }
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

void ReadSets(IntSet& a, IntSet& b) {
    IntSet first(ReadNumbers(ReadLine("Элементы A через пробел> ")));
    IntSet second(ReadNumbers(ReadLine("Элементы B через пробел> ")));
    a = std::move(first);
    b = std::move(second);
}

void setMenu(IntSet& a, IntSet& b) {
    while (true) {
        std::cout << "\n=== Множества ===\n"
                  << "Элементов в A: " << a.GetCount() << ", в B: " << b.GetCount() << '\n'
                  << " 1. Добавить в A        6. Пересечение\n"
                     " 2. Удалить из A        7. Разности\n"
                     " 3. Найти в A           8. Проверить включение\n"
                     " 4. Показать A и B      9. Проверить равенство\n"
                     " 5. Объединение        10. Задать A и B списками\n"
                     " 0. Назад\n";
        try {
            switch (ReadInt("Выбор> ")) {
                case 0: return;
                case 1:
                    std::cout << (a.Insert(ReadInt("Элемент> ")) ? "Добавлен\n" : "Уже есть в A\n");
                    break;
                case 2:
                    std::cout << (a.Remove(ReadInt("Элемент> ")) ? "Удалён\n" : "Не найден\n");
                    break;
                case 3:
                    std::cout << (a.Contains(ReadInt("Элемент> ")) ? "Есть в A\n" : "Нет в A\n");
                    break;
                case 4:
                    PrintSet("A", a);
                    PrintSet("B", b);
                    break;
                case 5: PrintSet("Объединение", a.Union(b)); break;
                case 6: PrintSet("Пересечение", a.Intersection(b)); break;
                case 7:
                    PrintSet("Разность A и B", a.Difference(b));
                    PrintSet("Разность B и A", b.Difference(a));
                    break;
                case 8:
                    std::cout << "A входит в B: " << (a.IsSubsetOf(b) ? "да" : "нет") << '\n';
                    std::cout << "B входит в A: " << (b.IsSubsetOf(a) ? "да" : "нет") << '\n';
                    break;
                case 9:
                    std::cout << "A и B равны: " << (a == b ? "да" : "нет") << '\n';
                    break;
                case 10: ReadSets(a, b); break;
                default: std::cout << "Ошибка: выберите пункт от 0 до 10\n";
            }
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}

int main() {
    Tree tree;
    IntSet a, b;
    while (true) {
        std::cout << "\n=== Главное меню ===\n"
                     "1. AVL-дерево\n"
                     "2. Множества\n"
                     "0. Выход\n";
        try {
            switch (ReadInt("Выбор> ")) {
                case 0: return 0;
                case 1: treeMenu(tree); break;
                case 2: setMenu(a, b); break;
                default: std::cout << "Ошибка: выберите пункт от 0 до 2\n";
            }
        } catch (const EndOfInput&) {
            std::cout << '\n';
            return 0;
        } catch (const std::exception& error) {
            std::cout << "Ошибка: " << error.what() << '\n';
        }
    }
}
