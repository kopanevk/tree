#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace Utf8 {
    char32_t Read(std::string_view text, std::size_t& offset);
    void Append(std::string& text, char32_t symbol);
    bool IsSpace(char32_t symbol) noexcept;
    bool IsLineBreak(char32_t symbol) noexcept;
}
