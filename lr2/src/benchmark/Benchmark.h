#pragma once

#include "../text/TextLayout.h"
#include <cstdint>
#include <iosfwd>

struct Timing {
    double buildMs;
    double searchMs;
    double sortMs;
};

struct Comparison {
    Timing tree;
    Timing hash;
    std::size_t uniqueWords;
    std::size_t queries;
    bool same;
};

DynamicArray<std::string> GenerateWords(std::size_t count, std::size_t vocabulary,
                                       std::size_t minLength, std::size_t maxLength, std::uint32_t seed);
std::string JoinWords(const DynamicArray<std::string>& words, std::size_t perLine);
Comparison CompareIndexes(const Layout& layout);
void RunBenchmark(bool quick, const std::string& outputPath, std::ostream& output);
