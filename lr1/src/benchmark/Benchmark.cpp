#include "tree/AVLTree.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string_view>

#ifndef BENCHMARK_FLAGS
#define BENCHMARK_FLAGS "unknown"
#endif

namespace {
    using Clock = std::chrono::steady_clock;
    constexpr std::uint32_t Seed = 42;
    constexpr int MaxCount = 100000000;

    struct Result {
        double insertMs;
        double searchMs;
        double removeMs;
        int height;
    };

    int ReadCount(std::string_view text) {
        int count = 0;
        auto result = std::from_chars(text.data(), text.data() + text.size(), count);
        if (result.ec != std::errc() || result.ptr != text.data() + text.size() ||
            count < 1 || count > MaxCount)
            throw std::invalid_argument("Размер должен быть целым числом от 1 до 100000000");
        return count;
    }

    double Milliseconds(Clock::time_point start, Clock::time_point end) {
        return std::chrono::duration<double, std::milli>(end - start).count();
    }

    Result Measure(int count) {
        DynamicArray<int> keys(count);
        int* first = &keys[0];
        std::iota(first, first + count, 0);
        std::mt19937 generator(Seed);
        std::shuffle(first, first + count, generator);

        AVLTree<int, int> tree;
        int inserted = 0;
        int found = 0;
        int removed = 0;

        std::cerr << "N=" << count << " вставка\n";
        auto start = Clock::now();
        for (int i = 0; i < keys.GetSize(); ++i)
            inserted += tree.Insert(keys[i], keys[i]);
        auto insertEnd = Clock::now();

        int height = tree.GetHeight();
        if (inserted != count || tree.GetCount() != static_cast<std::size_t>(count))
            throw std::runtime_error("Вставлены не все ключи");

        std::cerr << "N=" << count << " поиск\n";
        auto searchStart = Clock::now();
        for (int i = 0; i < keys.GetSize(); ++i)
            found += tree.Contains(keys[i]);
        auto searchEnd = Clock::now();

        if (found != count)
            throw std::runtime_error("Найдены не все ключи");

        std::cerr << "N=" << count << " удаление\n";
        auto removeStart = Clock::now();
        for (int i = 0; i < keys.GetSize(); ++i)
            removed += tree.Remove(keys[i]);
        auto removeEnd = Clock::now();

        if (removed != count || tree.GetCount() != 0)
            throw std::runtime_error("Удалены не все ключи");

        return {Milliseconds(start, insertEnd), Milliseconds(searchStart, searchEnd),
                Milliseconds(removeStart, removeEnd), height};
    }
}

int main(int argc, char** argv) {
    try {
        if (argc < 3)
            throw std::invalid_argument("Использование: benchmark <путь.csv> <N> [N ...]");

        DynamicArray<int> counts(argc - 2);
        for (int i = 0; i < counts.GetSize(); ++i)
            counts[i] = ReadCount(argv[i + 2]);

        std::ofstream file(argv[1]);
        file.exceptions(std::ios::failbit | std::ios::badbit);
        file << "n,seed,insert_ms,search_ms,remove_ms,height,compiler,flags\n";
        file << std::fixed << std::setprecision(6);
        for (int i = 0; i < counts.GetSize(); ++i) {
            int count = counts[i];
            Result result = Measure(count);
            file << count << ',' << Seed << ',' << result.insertMs << ',' << result.searchMs
                 << ',' << result.removeMs << ',' << result.height << ',' << std::quoted(__VERSION__)
                 << ',' << std::quoted(BENCHMARK_FLAGS) << '\n' << std::flush;
            std::cerr << "N=" << count << " готово\n";
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка замеров: " << error.what() << '\n';
        return 1;
    }
}
