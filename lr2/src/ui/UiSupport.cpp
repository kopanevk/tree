#include "UiSupport.h"
#include "../benchmark/Benchmark.h"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <utility>

const char* StructureName(IndexKind kind) noexcept {
    return kind == IndexKind::Tree ? "AVL-дерево" : "Хеш-таблица";
}

Session BuildSession(std::string text, Options options) {
    Layout layout = MakeLayout(text, options.pageSize, options.lineWidth);
    AlphabeticIndex index(options.kind);
    index.Build(layout);
    return {std::move(text), options, std::move(layout), std::move(index)};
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

std::string ReadTextFile(const std::string& path) {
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
    return text;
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
