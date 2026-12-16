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

    Tree::Entry ReadEntry(std::string_view token) {
        auto separator = token.find('=');
        if (separator == std::string_view::npos) {
            int key = ReadNumber<int>(token);
            return {key, key};
        }
        return {ReadNumber<int>(token.substr(0, separator)),
                ReadNumber<int>(token.substr(separator + 1))};
    }

    Tree::ParentPair ReadPair(std::string_view token) {
        auto separator = token.find(':');
        if (separator == std::string_view::npos)
            throw std::invalid_argument("Ожидалась пара ключ=значение:родитель");
        auto entry = ReadEntry(token.substr(0, separator));
        auto parent = token.substr(separator + 1);
        if (parent == "-" || parent == "—")
            return {entry, std::nullopt};
        return {entry, ReadNumber<int>(parent)};
    }

    template <class T, class Parse>
    DynamicArray<T> ReadItems(const std::string& line, Parse parse) {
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
        DynamicArray<T> items(count);
        for (int i = 0; i < count; ++i) {
            input >> token;
            items[i] = parse(token);
        }
        return items;
    }

    TreePart ReadTreePart(std::string_view& text) {
        auto name = text.substr(0, std::string_view("К").size());
        TreePart part;
        if (name == "К")
            part = TreePart::Root;
        else if (name == "Л")
            part = TreePart::Left;
        else if (name == "П")
            part = TreePart::Right;
        else
            throw std::invalid_argument("Ожидалась часть К, Л или П");
        text.remove_prefix(name.size());
        return part;
    }

    TraversalOrder ReadTraversalOrder(std::string_view text) {
        TraversalOrder order{ReadTreePart(text), ReadTreePart(text), ReadTreePart(text)};
        if (!text.empty())
            throw std::invalid_argument("Лишние символы в порядке обхода");
        return order;
    }

    class Console {
    private:
        std::istream& input_;
        std::ostream& output_;
        Tree tree_;

        std::string ReadLine(const char* prompt);
        int ReadInt(const char* prompt);
        Tree ReadTree();
        IntSet ReadSet(const char* prompt);
        void PrintMenu();
        void PrintState();
        void InsertValues();
        void FindValue();
        void Generate();
        void PrintTraversal();
        void PrintEntries(const char* label, const Tree& tree,
                          TraversalOrder order = TraversalOrder::LKP,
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
        auto line = ReadLine("Пары ключ=значение:родитель через пробел, для корня родитель — дефис> ");
        return Tree::FromPairs(ReadItems<Tree::ParentPair>(line, ReadPair));
    }

    IntSet Console::ReadSet(const char* prompt) {
        auto values = ReadItems<int>(ReadLine(prompt), ReadNumber<int>);
        return IntSet(values);
    }

    void Console::PrintMenu() {
        output_ << "\nAVL-дерево поиска\n"
                   " 1  Вставить записи      2  Найти по ключу       3  Удалить по ключу\n"
                   " 4  Импортировать пары   5  Сгенерировать числа  6  Показать обход\n"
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
        auto line = ReadLine("Записи ключ=значение через пробел> ");
        auto entries = ReadItems<Tree::Entry>(line, ReadEntry);
        int count = entries.GetSize();
        if (count == 0)
            throw std::invalid_argument("Введите хотя бы одну запись");

        int inserted = 0;
        for (int i = 0; i < entries.GetSize(); ++i)
            inserted += tree_.Insert(entries[i]);
        output_ << "Добавлено: " << inserted << ", дубликатов: " << count - inserted << '\n';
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
        for (int i = 0; i < values.GetSize(); ++i)
            generated.Insert(values[i], values[i]);
        tree_ = std::move(generated);
        output_ << "Дерево сгенерировано. Начальное значение: " << seed << '\n';
    }

    void Console::PrintTraversal() {
        std::string line = ReadLine("Порядок КЛП, КПЛ, ЛПК, ЛКП, ПЛК, ПКЛ [ЛКП]> ");
        auto text = Trim(line);
        auto order = text.empty() ? TraversalOrder::LKP : ReadTraversalOrder(text);
        PrintEntries("Обход", tree_, order, PreviewCount);
    }

    void Console::PrintEntries(const char* label, const Tree& tree, TraversalOrder order,
                               std::size_t limit) {
        output_ << label << ':';
        if (tree.GetCount() == 0) {
            output_ << " пусто\n";
            return;
        }
        auto enumerator = tree.GetEnumerator(order);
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
        IntSet first = ReadSet("Элементы A через пробел> ");
        IntSet second = ReadSet("Элементы B через пробел> ");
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
        Tree mapped = tree_.Map([](const Tree::Entry& entry) {
            if (entry.value == std::numeric_limits<int>::min())
                throw std::overflow_error("Смена знака выходит за диапазон int");
            return Tree::Entry{entry.key, -entry.value};
        });
        PrintEntries("Map", mapped);
    }

    void Console::PrintWhere() {
        int lower = ReadInt("Оставить записи со значением не меньше> ");
        Tree filtered = tree_.Where([=](const Tree::Entry& entry) { return entry.value >= lower; });
        PrintEntries("Where", filtered);
    }

    void Console::PrintReduce() {
        auto sum = tree_.Reduce([](const Tree::Entry& entry, std::int64_t total) {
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
            case 4:
                tree_ = ReadTree();
                output_ << "Дерево импортировано\n";
                break;
            case 5: Generate(); break;
            case 6: PrintTraversal(); break;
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
