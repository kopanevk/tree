#include "Benchmark.h"
#include "../../lib/index/AlphabeticIndex.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <utility>
#include <random>
#include <sstream>
#include <stdexcept>

namespace {
    using Clock = std::chrono::steady_clock;
    constexpr std::size_t Rounds = 3;
    constexpr std::uint32_t Seed = 42;
    constexpr std::size_t PageSize = 2000;
    constexpr std::size_t LineWidth = 80;

    struct Measurement {
        AlphabeticIndex index;
        AlphabeticIndex::Entries entries;
        Timing timing{};
        std::size_t found = 0;
        std::uint64_t pagesFound = 0;
    };

    enum class InputOrder { Sorted, Reverse, Random };

    double Milliseconds(Clock::time_point start, Clock::time_point end) {
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    DynamicArray<WordKey> MakeQueries(const Layout& layout) {
        DynamicArray<WordKey> queries;
        for (const auto& occurrence : layout.words) {
            WordKey key(occurrence.word);
            if (!key.Text().empty())
                queries.Append(std::move(key));
        }
        return queries;
    }

    Measurement Measure(IndexKind kind, const Layout& layout, const DynamicArray<WordKey>& queries) {
        const auto start = Clock::now();
        Measurement result{AlphabeticIndex(kind), {}};
        result.index.Build(layout);
        const auto buildEnd = Clock::now();

        for (const WordKey& query : queries) {
            if (const Pages* pages = result.index.Find(query)) {
                ++result.found;
                result.pagesFound += static_cast<std::uint64_t>(pages->GetSize());
            }
        }
        const auto searchEnd = Clock::now();

        result.entries = result.index.GetSortedEntries();
        const auto sortEnd = Clock::now();
        result.timing = {Milliseconds(start, buildEnd), Milliseconds(buildEnd, searchEnd),
                         Milliseconds(searchEnd, sortEnd)};
        return result;
    }

    Comparison MeasurePair(const Layout& layout, const DynamicArray<WordKey>& queries, bool treeFirst) {
        const auto firstKind = treeFirst ? IndexKind::Tree : IndexKind::Hash;
        const auto secondKind = treeFirst ? IndexKind::Hash : IndexKind::Tree;
        const auto first = Measure(firstKind, layout, queries);
        const auto second = Measure(secondKind, layout, queries);
        const auto& tree = treeFirst ? first : second;
        const auto& hash = treeFirst ? second : first;
        const auto count = static_cast<std::size_t>(queries.GetSize());
        const bool same = tree.found == count && hash.found == count &&
                          tree.pagesFound == hash.pagesFound && SameEntries(tree.entries, hash.entries);
        return {tree.timing, hash.timing, tree.index.GetCount(), count, same};
    }

    double Median(const std::array<Timing, Rounds>& timings, double Timing::* phase) {
        std::array<double, Rounds> values{};
        for (std::size_t i = 0; i < timings.size(); ++i)
            values[i] = timings[i].*phase;
        std::sort(values.begin(), values.end());
        return values[values.size() / 2];
    }

    Timing MedianTiming(const std::array<Timing, Rounds>& timings) {
        return {Median(timings, &Timing::buildMs), Median(timings, &Timing::searchMs),
                Median(timings, &Timing::sortMs)};
    }

    Comparison MeasureMedian(const Layout& layout) {
        const auto queries = MakeQueries(layout);
        std::array<Timing, Rounds> tree{};
        std::array<Timing, Rounds> hash{};
        std::size_t uniqueWords = 0;
        for (std::size_t round = 0; round < Rounds; ++round) {
            const Comparison result = MeasurePair(layout, queries, round % 2 == 0);
            if (!result.same)
                throw std::runtime_error("Дерево и хеш-таблица дали разные указатели");
            uniqueWords = result.uniqueWords;
            tree[round] = result.tree;
            hash[round] = result.hash;
        }
        return {MedianTiming(tree), MedianTiming(hash), uniqueWords,
                static_cast<std::size_t>(queries.GetSize()), true};
    }

    void WriteTiming(std::ostream& csv, std::ostream& output, const char* structure,
                     const char* order, std::size_t count, const Comparison& result, Timing timing) {
        csv << structure << ',' << order << ',' << count << ',' << result.uniqueWords << ','
            << result.queries << ',' << Seed << ',' << Rounds << ',' << timing.buildMs << ','
            << timing.searchMs << ',' << timing.sortMs << '\n';
        output << structure << "   " << order << "   " << count << "   "
               << timing.buildMs << "   " << timing.searchMs << "   " << timing.sortMs << '\n';
    }
}

DynamicArray<std::string> GenerateWords(std::size_t count, std::size_t vocabulary,
                                       std::size_t minLength, std::size_t maxLength, std::uint32_t seed) {
    if (vocabulary == 0)
        throw std::invalid_argument("Размер словаря генератора должен быть положительным");
    if (minLength == 0 || minLength > maxLength)
        throw std::invalid_argument("Некорректный диапазон длин слов");
    if (count == 0)
        return {};

    constexpr auto limit = std::numeric_limits<int>::max();
    if (count > limit || vocabulary > limit)
        throw std::length_error("Слишком много слов для динамического массива");

    std::mt19937 generator(seed);
    std::uniform_int_distribution<std::size_t> lengths(minLength, maxLength);
    std::uniform_int_distribution<int> letters('a', 'z');
    DynamicArray<std::string> dictionary(static_cast<int>(vocabulary));
    for (auto& word : dictionary) {
        word.resize(lengths(generator));
        for (char& letter : word)
            letter = static_cast<char>(letters(generator));
    }

    std::uniform_int_distribution<std::size_t> pick(0, vocabulary - 1);
    DynamicArray<std::string> words(static_cast<int>(count));
    for (auto& word : words)
        word = dictionary[static_cast<int>(pick(generator))];
    return words;
}

std::string JoinWords(const DynamicArray<std::string>& words, std::size_t perLine) {
    if (perLine == 0)
        throw std::invalid_argument("Число слов в строке должно быть положительным");

    std::string text;
    for (int i = 0; i < words.GetSize(); ++i) {
        if (i != 0)
            text += i % perLine == 0 ? '\n' : ' ';
        text += words[i];
    }
    return text;
}

Comparison CompareIndexes(const Layout& layout) {
    return MeasurePair(layout, MakeQueries(layout), true);
}

void RunBenchmark(bool quick, const std::string& outputPath, std::ostream& output) {
    if (outputPath.empty())
        throw std::invalid_argument("Укажите путь к CSV");

    constexpr std::size_t sizes[] = {1000, 2000, 5000, 10000, 20000, 50000, 100000,
                                      200000, 500000, 1000000, 2000000, 5000000};
    struct OrderedCase {
        InputOrder order;
        const char* name;
    };
    constexpr OrderedCase orders[] = {
        {InputOrder::Sorted, "sorted"},
        {InputOrder::Reverse, "reverse"},
        {InputOrder::Random, "random"}
    };

    std::ostringstream csv;
    csv.imbue(std::locale::classic());
    csv << std::fixed << std::setprecision(6);
    csv << "structure,order,n,unique_words,queries,seed,rounds,build_ms,search_ms,sort_ms\n";
    output << "Структура   порядок   слов   построение (мс)   поиск (мс)   по алфавиту (мс)\n";
    for (auto count : sizes) {
        if (quick && count > 100000)
            break;
        const auto randomWords = GenerateWords(count, std::max<std::size_t>(10, count / 5), 2, 10, Seed);
        auto orderedWords = randomWords;
        std::sort(orderedWords.begin(), orderedWords.end());
        for (const auto& input : orders) {
            if (input.order == InputOrder::Reverse)
                std::reverse(orderedWords.begin(), orderedWords.end());
            const auto& words = input.order == InputOrder::Random ? randomWords : orderedWords;
            const Layout layout = MakeLayout(JoinWords(words, 12), PageSize, LineWidth);
            const Comparison result = MeasureMedian(layout);
            WriteTiming(csv, output, "AVL", input.name, count, result, result.tree);
            WriteTiming(csv, output, "hash", input.name, count, result, result.hash);
            output.flush();
        }
    }

    const std::filesystem::path path(outputPath);
    if (path.has_parent_path())
        std::filesystem::create_directories(path.parent_path());
    std::ofstream file;
    file.exceptions(std::ios::failbit | std::ios::badbit);
    file.open(path);
    file << csv.str();
    file.close();
    output << "Результаты сохранены в " << outputPath << '\n';
}
