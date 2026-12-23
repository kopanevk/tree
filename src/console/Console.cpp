#include "Console.h"
#include "set/Set.h"
#include "tree/AVLTree.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <istream>
#include <limits>
#include <ostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>

namespace {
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

    class Console {
    private:
        std::istream& input_;
        std::ostream& output_;
        Tree tree_;

        std::string ReadLine(const char* prompt);
        int ReadInt(const char* prompt);
        Tree ReadTree();
        void PrintMenu();
        void PrintState();
        void InsertValues();
        void InsertEntry();
        void FindValue();
        void Generate();
        void PrintEntries(const char* label, const Tree& tree,
                          std::size_t limit = std::numeric_limits<std::size_t>::max());
        void PrintSet(const char* label, const IntSet& values);
        void PrintSetOperations();
        void ExtractSubtree();
        void PrintMap();
        void PrintWhere();
        void PrintReduce();
        void CompareAndMerge();
        void Execute(int command);

    public:
        Console(std::istream& input, std::ostream& output) : input_(input), output_(output) {}
        void Run();
    };

    std::string Console::ReadLine(const char* prompt) {
        output_ << prompt << std::flush;
        std::string line;
        if (!std::getline(input_, line))
            throw EndOfInput{};
        return line;
    }

    int Console::ReadInt(const char* prompt) {
        return ReadNumber<int>(ReadLine(prompt));
    }

    Tree Console::ReadTree() {
        Tree other;
        InsertKeys(other, ReadNumbers(ReadLine("Ключи второго дерева в порядке вставки> ")));
        return other;
    }

    void Console::PrintMenu() {
        output_ << "\nAVL-дерево поиска\n"
                   " 1  Вставить числа       2  Найти по ключу       3  Удалить по ключу\n"
                   " 4  Добавить запись      5  Сгенерировать числа  6  Обход ЛКП\n"
                   " 7  Операции множеств    8  Извлечь ветвь        9  Проверить вхождение ветви\n"
                   "10  Map (знак значения) 11  Where (порог)       12  Reduce (сумма значений)\n"
                   "13  Сравнить и слить    14  Очистить           15  Показать меню\n"
                   "16  Показать схему дерева слева направо\n"
                   " 0  Выход\n\n";
    }

    void Console::PrintState() {
        output_ << "Узлов: " << tree_.GetCount() << ", высота: " << tree_.GetHeight() << '\n';
    }

    void Console::InsertValues() {
        auto keys = ReadNumbers(ReadLine("Числа через пробел (значение равно ключу)> "));
        int count = keys.GetSize();
        if (count == 0)
            throw std::invalid_argument("Введите хотя бы одно число");

        int inserted = InsertKeys(tree_, keys);
        output_ << "Добавлено: " << inserted << ", дубликатов: " << count - inserted << '\n';
    }

    void Console::InsertEntry() {
        int key = ReadInt("Ключ> ");
        int value = ReadInt("Значение> ");
        output_ << (tree_.Insert(key, value) ? "Запись добавлена\n" : "Ключ уже существует\n");
    }

    void Console::FindValue() {
        const int* value = tree_.Find(ReadInt("Ключ> "));
        if (value != nullptr)
            output_ << "Найдено значение: " << *value << '\n';
        else
            output_ << "Не найден\n";
    }

    void Console::Generate() {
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
        tree_ = std::move(generated);
        output_ << "Дерево сгенерировано. Начальное значение: " << seed << '\n';
    }

    void Console::PrintEntries(const char* label, const Tree& tree, std::size_t limit) {
        output_ << label << ':';
        if (tree.GetCount() == 0) {
            output_ << " пусто\n";
            return;
        }
        auto enumerator = tree.GetEnumerator();
        std::size_t index = 0;
        while (index < limit && enumerator->MoveNext()) {
            const auto& entry = enumerator->GetCurrent();
            output_ << ' ' << entry.key << '=' << entry.value;
            ++index;
        }
        if (index < tree.GetCount())
            output_ << " …";
        output_ << '\n';
    }

    void Console::PrintSet(const char* label, const IntSet& values) {
        output_ << label << ':';
        if (values.GetCount() == 0)
            output_ << " пусто";
        values.ForEach([&](int value) { output_ << ' ' << value; });
        output_ << '\n';
    }

    void Console::PrintSetOperations() {
        IntSet first(ReadNumbers(ReadLine("Элементы A через пробел> ")));
        IntSet second(ReadNumbers(ReadLine("Элементы B через пробел> ")));
        PrintSet("Объединение", first.Union(second));
        PrintSet("Пересечение", first.Intersection(second));
        PrintSet("Разность A и B", first.Difference(second));
        PrintSet("Разность B и A", second.Difference(first));
        output_ << "A входит в B: " << (first.IsSubsetOf(second) ? "да" : "нет") << '\n';
        output_ << "B входит в A: " << (second.IsSubsetOf(first) ? "да" : "нет") << '\n';
        output_ << "A и B равны: " << (first == second ? "да" : "нет") << '\n';
    }

    void Console::ExtractSubtree() {
        Tree branch = tree_.GetSubtree(ReadInt("Ключ корня ветви> "));
        PrintEntries("Поддерево", branch);
    }

    void Console::PrintMap() {
        Tree mapped = tree_.Map([](const Tree::KeyValue& entry) {
            if (entry.value == std::numeric_limits<int>::min())
                throw std::overflow_error("Смена знака выходит за диапазон int");
            return Tree::KeyValue{entry.key, -entry.value};
        });
        PrintEntries("Map", mapped);
    }

    void Console::PrintWhere() {
        int lower = ReadInt("Оставить записи со значением не меньше> ");
        Tree filtered = tree_.Where([=](const Tree::KeyValue& entry) { return entry.value >= lower; });
        PrintEntries("Where", filtered);
    }

    void Console::PrintReduce() {
        auto sum = tree_.Reduce([](const Tree::KeyValue& entry, std::int64_t total) {
            return total + entry.value;
        }, std::int64_t{0});
        output_ << "Сумма: " << sum << '\n';
    }

    void Console::CompareAndMerge() {
        Tree other = ReadTree();
        output_ << (tree_ == other ? "Ключи совпадают\n" : "Ключи различаются\n");
        PrintEntries("Слияние", tree_ + other);
    }

    void Console::Execute(int command) {
        switch (command) {
            case 1: InsertValues(); break;
            case 2: FindValue(); break;
            case 3:
                output_ << (tree_.Remove(ReadInt("Ключ> ")) ? "Удалён\n" : "Не найден\n");
                break;
            case 4: InsertEntry(); break;
            case 5: Generate(); break;
            case 6: PrintEntries("Обход", tree_, PreviewCount); break;
            case 7: PrintSetOperations(); break;
            case 8: ExtractSubtree(); break;
            case 9:
                output_ << (tree_.ContainsSubtree(ReadTree()) ? "Поддерево найдено\n" : "Поддерево не найдено\n");
                break;
            case 10: PrintMap(); break;
            case 11: PrintWhere(); break;
            case 12: PrintReduce(); break;
            case 13: CompareAndMerge(); break;
            case 14:
                tree_ = Tree();
                output_ << "Дерево очищено\n";
                break;
            case 15: PrintMenu(); break;
            case 16:
                output_ << "Дерево:\n";
                WriteTreeDiagram(output_, tree_);
                break;
            default: throw std::invalid_argument("Неизвестная команда");
        }
    }

    void Console::Run() {
        PrintMenu();
        try {
            for (;;) {
                try {
                    int command = ReadInt("Команда [15 — меню]> ");
                    if (command == 0)
                        return;
                    Execute(command);
                    PrintState();
                } catch (const std::exception& error) {
                    output_ << "Ошибка: " << error.what() << '\n';
                }
            }
        } catch (const EndOfInput&) {
            output_ << '\n';
        }
    }
}

void RunConsole(std::istream& input, std::ostream& output) {
    Console console(input, output);
    console.Run();
}
