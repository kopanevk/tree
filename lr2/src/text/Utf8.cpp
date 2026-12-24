#include "Utf8.h"
#include <stdexcept>

namespace {
    std::invalid_argument InvalidUtf8() {
        return std::invalid_argument("Текст должен быть в кодировке UTF-8");
    }

    void AppendContinuation(std::string& text, char32_t symbol) {
        text += static_cast<char>(0x80 | (symbol & 0x3f));
    }
}

char32_t Utf8::Read(std::string_view text, std::size_t& offset) {
    if (offset >= text.size())
        throw InvalidUtf8();

    const auto first = static_cast<unsigned char>(text[offset]);
    if (first < 0x80) {
        ++offset;
        return first;
    }

    std::size_t length;
    char32_t symbol;
    char32_t minimum;
    if (first >= 0xc2 && first <= 0xdf) {
        length = 2;
        symbol = first & 0x1f;
        minimum = 0x80;
    } else if (first >= 0xe0 && first <= 0xef) {
        length = 3;
        symbol = first & 0x0f;
        minimum = 0x800;
    } else if (first >= 0xf0 && first <= 0xf4) {
        length = 4;
        symbol = first & 0x07;
        minimum = 0x10000;
    } else {
        throw InvalidUtf8();
    }

    if (length > text.size() - offset)
        throw InvalidUtf8();
    for (std::size_t i = 1; i < length; ++i) {
        const auto next = static_cast<unsigned char>(text[offset + i]);
        if ((next & 0xc0) != 0x80)
            throw InvalidUtf8();
        symbol = (symbol << 6) | (next & 0x3f);
    }

    if (symbol < minimum || symbol > 0x10ffff || (symbol >= 0xd800 && symbol <= 0xdfff))
        throw InvalidUtf8();
    offset += length;
    return symbol;
}

void Utf8::Append(std::string& text, char32_t symbol) {
    if (symbol < 0x80) {
        text += static_cast<char>(symbol);
    } else if (symbol < 0x800) {
        text += static_cast<char>(0xc0 | (symbol >> 6));
        AppendContinuation(text, symbol);
    } else if (symbol < 0x10000) {
        text += static_cast<char>(0xe0 | (symbol >> 12));
        AppendContinuation(text, symbol >> 6);
        AppendContinuation(text, symbol);
    } else {
        text += static_cast<char>(0xf0 | (symbol >> 18));
        AppendContinuation(text, symbol >> 12);
        AppendContinuation(text, symbol >> 6);
        AppendContinuation(text, symbol);
    }
}

bool Utf8::IsSpace(char32_t symbol) noexcept {
    return (symbol >= U'\t' && symbol <= U'\r') || symbol == U' ' || symbol == 0x85 ||
           symbol == 0xa0 || symbol == 0x1680 || (symbol >= 0x2000 && symbol <= 0x200a) ||
           symbol == 0x2028 || symbol == 0x2029 || symbol == 0x202f ||
           symbol == 0x205f || symbol == 0x3000;
}

bool Utf8::IsLineBreak(char32_t symbol) noexcept {
    return symbol == U'\n' || symbol == U'\r' || symbol == 0x85 ||
           symbol == 0x2028 || symbol == 0x2029;
}
