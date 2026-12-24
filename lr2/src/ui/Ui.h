#pragma once

#include <filesystem>
#include <iosfwd>

void RunConsole(std::istream& input, std::ostream& output, const std::filesystem::path& projectDir = ".");
