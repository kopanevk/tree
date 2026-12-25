#include "UiSupport.h"
#include "../benchmark/Benchmark.h"
#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <utility>

const char* StructureName(IndexKind kind) noexcept {
    return kind == IndexKind::Tree ? "AVL-дерево" : "Хеш-таблица";
}

std::string BookLabel(int index, const std::string& title) {
    return std::to_string(index + 1) + ". " + title;
}

std::string_view Trim(std::string_view text) {
    constexpr std::string_view whitespace = " \t\r";
    const auto first = text.find_first_not_of(whitespace);
    if (first == std::string_view::npos)
        return {};
    return text.substr(first, text.find_last_not_of(whitespace) - first + 1);
}

std::size_t ReadUnsigned(std::string_view text) {
    std::size_t value = 0;
    if (text.empty())
        throw std::invalid_argument("Введите целое неотрицательное число");
    const char* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end)
        throw std::invalid_argument("Введите целое неотрицательное число");
    return value;
}

Book ReadBook(const std::string& path, Options options) {
    std::error_code error;
    const auto status = std::filesystem::status(path, error);
    if (error || !std::filesystem::exists(status))
        throw std::runtime_error("Не удалось открыть «" + path + "»");
    if (!std::filesystem::is_regular_file(status))
        throw std::runtime_error("Не удалось прочитать «" + path + "»: ожидается обычный файл");

    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Не удалось открыть «" + path + "»");
    std::string text;
    char buffer[8192];
    while (file) {
        file.read(buffer, sizeof(buffer));
        text.append(buffer, static_cast<std::size_t>(file.gcount()));
    }
    if (file.bad() || !file.eof())
        throw std::runtime_error("Не удалось прочитать «" + path + "»");
    return Book(std::filesystem::path(path).filename().string(), std::move(text), options);
}

int AddBooks(Library& library, const DynamicArray<std::string>& paths, Options options) {
    if (paths.GetSize() == 0)
        throw std::invalid_argument("Нет файлов для загрузки");
    // При ошибке чтения одной из книг библиотека останется прежней.
    DynamicArray<Book> books;
    for (const auto& path : paths)
        books.Append(ReadBook(path, options));

    const int first = library.GetCount();
    for (auto& book : books)
        library.AddBook(std::move(book));
    return first;
}

int AddClassics(Library& library, const std::filesystem::path& folder, Options options) {
    DynamicArray<std::string> files;
    for (const auto& file : std::filesystem::directory_iterator(folder)) {
        if (file.is_regular_file() && file.path().extension() == ".txt")
            files.Append(file.path().string());
    }
    if (files.GetSize() == 0)
        throw std::runtime_error("В папке подборки нет книг");
    std::sort(files.begin(), files.end());
    return AddBooks(library, files, options);
}

void PrintComparison(std::ostream& output, const Comparison& result) {
    const auto printTiming = [&](IndexKind kind, Timing timing) {
        output << StructureName(kind) << "   " << timing.buildMs << "   "
               << timing.searchMs << "   " << timing.sortMs << '\n';
    };
    output << (result.same ? "Указатели совпадают" : "Указатели различаются")
           << ". Слов: " << result.uniqueWords << ", запросов: " << result.queries << '\n';
    output << "Структура   построение (мс)   поиск (мс)   по алфавиту (мс)\n";
    const auto previousFlags = output.flags();
    const auto previousPrecision = output.precision();
    output << std::fixed << std::setprecision(3);
    printTiming(IndexKind::Tree, result.tree);
    printTiming(IndexKind::Hash, result.hash);
    output.flags(previousFlags);
    output.precision(previousPrecision);
}
