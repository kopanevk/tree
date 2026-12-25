#pragma once

#include "../../lib/library/Library.h"
#include <filesystem>
#include <iosfwd>

struct Comparison;

const char* StructureName(IndexKind kind) noexcept;
Book ReadBook(const std::string& path, Options options);
int AddBooks(Library& library, const DynamicArray<std::string>& paths, Options options);
int AddClassics(Library& library, const std::filesystem::path& folder, Options options);
std::string BookLabel(int index, const std::string& title);
std::string_view Trim(std::string_view text);
std::size_t ReadUnsigned(std::string_view text);
void PrintComparison(std::ostream& output, const Comparison& result);
