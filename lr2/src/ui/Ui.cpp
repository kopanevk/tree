#include "Ui.h"
#include "UiSupport.h"
#include "../benchmark/Benchmark.h"
#include "../../tests/Tests.h"
#include <initializer_list>
#include <istream>
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace {
    struct EndOfInput {};

    struct WordCheck {
        const char* word;
        const char* expected;
    };

    struct Story {
        const char* file;
        std::size_t pageSize;
        std::size_t lineWidth;
        std::initializer_list<WordCheck> checks;
    };

    const Story nightReader{"story.txt", 160, 10, {
        {"радиоприёмник", "4, 5"}, {"ЁЖ!", "2, 7, 8"}, {"кто-то", "2"},
        {"все", "5"}, {"всё", "6"}, {"Лена", "1, 2, 5, 6, 8, 11"}
    }};

    const Story busRoute{"route.txt", 100, 8, {
        {"платформе", "19, 20"}, {"«ФОТОАТЕЛЬЕ»", "9, 12"}, {"кто-то", "16"},
        {"все", "20"}, {"всё", "15"}, {"бабушка", "7, 18, 20, 26"}
    }};

    class Console {
    public:
        Console(std::istream& input, std::ostream& output, const std::filesystem::path& projectDir)
            : input_(input), output_(output), projectDir_(projectDir) {
        }

        void Run();

    private:
        std::istream& input_;
        std::ostream& output_;
        std::filesystem::path projectDir_;
        Library library_;
        int selected_ = -1;
        int classics_ = -1;
        Book draft_;

        Book& Current() {
            return selected_ < 0 ? draft_ : library_.GetBook(selected_);
        }

        const Book& Current() const {
            return selected_ < 0 ? draft_ : library_.GetBook(selected_);
        }

        void LoadClassics();
        void SelectBook();
        void FindInLibrary();

        std::string ReadLine(const std::string& prompt);
        std::size_t ReadSize(const std::string& prompt, std::size_t fallback);
        void PrintMenu() const;
        void PrintState() const;
        void EnterText();
        void LoadText();
        void CheckStory(const Story& example);
        void GenerateText();
        void SetPageSize();
        void SelectStructure();
        void PrintText() const;
        void PrintPages();
        void PrintIndex() const;
        void FindWord();
        void Compare() const;
        void Execute(std::size_t command);
    };

    std::string Console::ReadLine(const std::string& prompt) {
        output_ << prompt << std::flush;
        std::string line;
        if (!std::getline(input_, line))
            throw EndOfInput{};
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        return line;
    }

    std::size_t Console::ReadSize(const std::string& prompt, std::size_t fallback) {
        const std::string line = ReadLine(prompt + " [" + std::to_string(fallback) + "]> ");
        const auto text = Trim(line);
        return text.empty() ? fallback : ReadUnsigned(text);
    }

    void Console::PrintMenu() const {
        output_ << "\nЭлектронная библиотека · Алфавитный указатель\n"
                   " 1  Ввести текст          2  Добавить файл        3  Сгенерировать текст\n"
                   " 4  Размеры разметки      5  Выбрать структуру    6  Показать исходный текст\n"
                   " 7  Показать страницы     8  Показать указатель   9  Найти в книге\n"
                   "10  Сравнить структуры   11  Запустить тесты     12  Быстрые замеры\n"
                   "13  Полные замеры        14  Показать меню\n"
                   "15  Проверить «Ночной читатель»     16  Проверить «Остановка по требованию»\n"
                   "17  Список и выбор книги            18  Найти во всей библиотеке\n"
                   "19  Загрузить подборку из 100 произведений\n"
                   " 0  Выход\n\n";
    }

    void Console::PrintState() const {
        const Book& book = Current();
        if (selected_ >= 0)
            output_ << "Открыта книга " << BookLabel(selected_, book.GetTitle()) << '\n';
        output_ << StructureName(book.GetOptions().kind) << ". Слов в тексте: "
                << book.GetLayout().words.GetSize() << ", страниц: " << book.GetLayout().pageCount
                << ", слов в указателе: " << book.GetIndex().GetCount() << '\n';
    }

    void Console::EnterText() {
        output_ << "Вводите текст. Пустая строка завершает ввод.\n";
        std::string text;
        for (std::string line = ReadLine(""); !line.empty(); line = ReadLine("")) {
            text += line;
            text += '\n';
        }
        selected_ = library_.AddBook(Book("Введённый текст", std::move(text), Current().GetOptions()));
    }

    void Console::LoadText() {
        const std::string path = ReadLine("Путь к файлу UTF-8> ");
        selected_ = library_.AddBook(ReadBook(path, Current().GetOptions()));
    }

    void Console::CheckStory(const Story& example) {
        const auto path = projectDir_ / example.file;
        const Options options{example.pageSize, example.lineWidth, Current().GetOptions().kind};
        auto story = ReadBook(path.string(), options);
        const auto otherKind = story.GetOptions().kind == IndexKind::Tree ? IndexKind::Hash : IndexKind::Tree;
        WordPageIndex other(otherKind);
        other.Build(story.GetLayout());

        const auto& tree = story.GetOptions().kind == IndexKind::Tree ? story.GetIndex() : other;
        const auto& hash = story.GetOptions().kind == IndexKind::Hash ? story.GetIndex() : other;
        const bool same = SameEntries(tree.GetSortedEntries(), hash.GetSortedEntries());
        output_ << '\n' << example.file << " — размер страницы " << options.pageSize
                << ", ширина строки " << options.lineWidth << '\n'
                << (same ? "Указатели совпадают" : "Указатели различаются") << '\n';

        bool passed = same;
        for (const auto& check : example.checks) {
            const auto* treePages = tree.Find(check.word);
            const auto* hashPages = hash.Find(check.word);
            const auto left = treePages ? PagesText(*treePages) : "нет слова";
            const auto right = hashPages ? PagesText(*hashPages) : "нет слова";
            if (left == check.expected && right == check.expected) {
                output_ << "[OK] " << check.word << " — " << left << '\n';
            } else {
                passed = false;
                output_ << "[Ошибка] " << check.word << " — ожидалось " << check.expected
                        << ", AVL — " << left << ", хеш-таблица — " << right << '\n';
            }
        }
        if (!passed)
            throw std::runtime_error("Проверка рассказа не пройдена. Текущий текст сохранён.");
        selected_ = library_.AddBook(std::move(story));
        output_ << "Проверка пройдена. Рассказ открыт. Пункт 7 — страницы, 9 — поиск.\n";
    }

    void Console::GenerateText() {
        const auto count = ReadSize("Число слов", 300);
        const auto vocabulary = ReadSize("Размер словаря генератора", 60);
        const auto minLength = ReadSize("Минимальная длина слова", 2);
        const auto maxLength = ReadSize("Максимальная длина слова", 8);
        const auto seed = ReadSize("Начальное значение генератора", 42);
        if (seed > std::numeric_limits<std::uint32_t>::max())
            throw std::invalid_argument("Начальное значение превышает допустимый диапазон");

        const auto words = GenerateWords(count, vocabulary, minLength, maxLength,
                                         static_cast<std::uint32_t>(seed));
        selected_ = library_.AddBook(Book("Сгенерированный текст", JoinWords(words, 12), Current().GetOptions()));
    }

    void Console::SetPageSize() {
        Book& book = Current();
        Options options = book.GetOptions();
        options.pageSize = ReadSize("Размер страницы в символах", options.pageSize);
        options.lineWidth = ReadSize("Ширина строки в символах", options.lineWidth);
        book.SetOptions(options);
    }

    void Console::SelectStructure() {
        Book& book = Current();
        const auto choice = ReadUnsigned(Trim(ReadLine("1 — AVL-дерево, 2 — хеш-таблица> ")));
        if (choice != 1 && choice != 2)
            throw std::invalid_argument("Выберите 1 или 2");
        Options options = book.GetOptions();
        options.kind = choice == 1 ? IndexKind::Tree : IndexKind::Hash;
        book.SetOptions(options);
    }

    void Console::PrintText() const {
        const Book& book = Current();
        if (book.GetText().empty()) {
            output_ << "(пустой текст)\n";
            return;
        }
        output_ << book.GetText();
        if (book.GetText().back() != '\n')
            output_ << '\n';
    }

    void Console::PrintPages() {
        const Book& book = Current();
        const auto& layout = book.GetLayout();
        if (layout.pageCount == 0) {
            output_ << "(страниц нет)\n";
            return;
        }

        const auto requested = ReadSize("Номер страницы, 0 — все", 0);
        if (requested > layout.pageCount)
            throw std::out_of_range("Такой страницы нет");

        PageNumber previous = 0;
        for (const Line& line : layout.lines) {
            if (requested != 0 && line.page != requested)
                continue;
            if (line.page != previous) {
                previous = line.page;
                output_ << "Страница " << line.page << " (лимит "
                        << PageCapacity(line.page, book.GetOptions().pageSize) << " симв.)\n";
            }
            output_ << line.text << '\n';
        }
    }

    void Console::PrintIndex() const {
        const auto entries = Current().GetIndex().GetSortedEntries();
        if (entries.GetSize() == 0)
            output_ << "(указатель пуст)\n";
        for (const auto* entry : entries)
            output_ << entry->key.Text() << " — " << PagesText(entry->value) << '\n';
    }

    void Console::FindWord() {
        const WordKey key(ReadLine("Слово> "));
        if (key.Text().empty())
            throw std::invalid_argument("Введите слово");

        if (const Pages* pages = Current().GetIndex().Find(key))
            output_ << key.Text() << " — страницы " << PagesText(*pages) << '\n';
        else
            output_ << "Слово «" << key.Text() << "» не найдено\n";
    }

    void Console::LoadClassics() {
        if (classics_ < 0) {
            output_ << "Строим указатели…\n" << std::flush;
            classics_ = AddClassics(library_, projectDir_ / "books", Current().GetOptions());
            output_ << "Добавлено книг: " << library_.GetCount() - classics_ << '\n';
        } else {
            output_ << "Подборка уже загружена.\n";
        }
        selected_ = classics_;
    }

    void Console::SelectBook() {
        if (library_.GetCount() == 0) {
            output_ << "Библиотека пуста. Добавьте книгу в пункте 2.\n";
            return;
        }
        for (int i = 0; i < library_.GetCount(); ++i) {
            const Book& book = library_.GetBook(i);
            output_ << BookLabel(i, book.GetTitle()) << " — страниц: " << book.GetLayout().pageCount
                    << ", " << StructureName(book.GetOptions().kind) << (i == selected_ ? " (открыта)" : "") << '\n';
        }
        const auto number = ReadSize("Номер книги, 0 — оставить текущую", 0);
        if (number > static_cast<std::size_t>(library_.GetCount()))
            throw std::out_of_range("Такой книги нет");
        if (number != 0)
            selected_ = static_cast<int>(number) - 1;
    }

    void Console::FindInLibrary() {
        if (library_.GetCount() == 0) {
            output_ << "Библиотека пуста. Добавьте книгу в пункте 2.\n";
            return;
        }
        const WordKey key(ReadLine("Слово> "));
        const auto results = library_.Find(key);
        if (results.GetSize() == 0)
            output_ << "Слово «" << key.Text() << "» не найдено в библиотеке\n";
        for (const auto& result : results)
            output_ << BookLabel(result.bookIndex, result.title) << " — страницы "
                    << PagesText(result.pages) << '\n';
    }

    void Console::Compare() const {
        PrintComparison(output_, CompareIndexes(Current().GetLayout()));
    }

    void Console::Execute(std::size_t command) {
        switch (command) {
            case 1: EnterText(); break;
            case 2: LoadText(); break;
            case 3: GenerateText(); break;
            case 4: SetPageSize(); break;
            case 5: SelectStructure(); break;
            case 6: PrintText(); break;
            case 7: PrintPages(); break;
            case 8: PrintIndex(); break;
            case 9: FindWord(); break;
            case 10: Compare(); break;
            case 11: runTests(output_); break;
            case 12: RunBenchmark(true, "build/results-quick.csv", output_); break;
            case 13: RunBenchmark(false, "results/results.csv", output_); break;
            case 15: CheckStory(nightReader); break;
            case 16: CheckStory(busRoute); break;
            case 17: SelectBook(); break;
            case 18: FindInLibrary(); break;
            case 19: LoadClassics(); break;
            default: throw std::invalid_argument("Выберите пункт от 0 до 19");
        }
    }

    void Console::Run() {
        try {
            for (;;) {
                PrintMenu();
                PrintState();
                try {
                    const auto command = ReadUnsigned(Trim(ReadLine("Команда> ")));
                    if (command == 0)
                        return;
                    if (command == 14)
                        continue;
                    Execute(command);
                } catch (const std::exception& error) {
                    output_ << "Ошибка: " << error.what() << '\n';
                }
            }
        } catch (const EndOfInput&) {
            output_ << '\n';
        }
    }
}

void RunConsole(std::istream& input, std::ostream& output, const std::filesystem::path& projectDir) {
    Console console(input, output, projectDir);
    console.Run();
}
