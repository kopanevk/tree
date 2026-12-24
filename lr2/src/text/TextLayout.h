#pragma once

#include "../../../lr1/lib/containers/DynamicArray.h"
#include <cstddef>
#include <string>
#include <string_view>

using PageNumber = std::size_t;

struct Line {
    std::string text;
    PageNumber page;
};

struct WordOccurrence {
    std::string word;
    PageNumber firstPage = 0;
    PageNumber lastPage = 0;
};

struct Layout {
    DynamicArray<Line> lines;
    DynamicArray<WordOccurrence> words;
    PageNumber pageCount = 0;
};

std::size_t TextLength(std::string_view text);
std::size_t PageCapacity(PageNumber page, std::size_t pageSize) noexcept;
Layout MakeLayout(std::string_view text, std::size_t pageSize, std::size_t lineWidth);
