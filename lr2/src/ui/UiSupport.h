#pragma once

#include "../../lib/index/AlphabeticIndex.h"
#include <iosfwd>

struct Comparison;

struct Options {
    std::size_t pageSize = 400;
    std::size_t lineWidth = 60;
    IndexKind kind = IndexKind::Tree;
};

struct Session {
    std::string text;
    Options options;
    Layout layout;
    AlphabeticIndex index;
};

const char* StructureName(IndexKind kind) noexcept;
Session BuildSession(std::string text, Options options);
std::string_view Trim(std::string_view text);
std::size_t ReadUnsigned(std::string_view text);
std::string ReadTextFile(const std::string& path);
void PrintComparison(std::ostream& output, const Comparison& result);
