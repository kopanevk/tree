#include "TextLayout.h"
#include "Utf8.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
    bool Fits(std::size_t available, std::size_t length, std::size_t separator) noexcept {
        return separator <= available && length <= available - separator;
    }

    class Builder {
    public:
        Builder(std::size_t pageSize, std::size_t lineWidth)
            : pageSize_(pageSize), lineWidth_(lineWidth) {
        }

        void AddWord(std::string_view word, std::size_t length);
        void EndLine();
        Layout Finish();

    private:
        const std::size_t pageSize_;
        const std::size_t lineWidth_;
        Layout layout_;
        std::string line_;
        std::size_t lineLength_ = 0;
        int firstWordOnLine_ = 0;
        int lastWordOnLine_ = 0;
        int lastWordOnPage_ = 0;
        std::size_t pageUsed_ = 0;

        void AddPart(std::string_view part, std::size_t length, int wordIndex);
    };

    void Builder::AddWord(std::string_view word, std::size_t length) {
        const int wordIndex = layout_.words.GetSize();
        layout_.words.Append({std::string(word)});
        if (length <= lineWidth_) {
            AddPart(word, length, wordIndex);
            return;
        }

        std::size_t offset = 0;
        while (length != 0) {
            const auto partLength = std::min(length, lineWidth_);
            const auto start = offset;
            for (std::size_t i = 0; i < partLength; ++i)
                Utf8::Read(word, offset);
            AddPart(word.substr(start, offset - start), partLength, wordIndex);
            length -= partLength;
        }
    }

    void Builder::AddPart(std::string_view part, std::size_t length, int wordIndex) {
        const std::size_t separator = !line_.empty() && lastWordOnLine_ != wordIndex ? 1 : 0;
        if (!Fits(lineWidth_ - lineLength_, length, separator))
            EndLine();

        if (line_.empty()) {
            firstWordOnLine_ = wordIndex;
        } else if (separator != 0) {
            line_ += ' ';
            ++lineLength_;
        }
        line_.append(part);
        lineLength_ += length;
        lastWordOnLine_ = wordIndex;
    }

    void Builder::EndLine() {
        if (line_.empty())
            return;

        auto& page = layout_.pageCount;
        std::size_t separator = lastWordOnPage_ == firstWordOnLine_ ? 0 : 1;
        if (page == 0 || !Fits(PageCapacity(page, pageSize_) - pageUsed_, lineLength_, separator)) {
            ++page;
            pageUsed_ = 0;
            separator = 0;
        }

        // Перенос между словами заменяет один пробел внутри страницы.
        pageUsed_ += lineLength_ + separator;
        for (auto i = firstWordOnLine_; i <= lastWordOnLine_; ++i) {
            auto& word = layout_.words[i];
            if (word.firstPage == 0)
                word.firstPage = page;
            word.lastPage = page;
        }
        lastWordOnPage_ = lastWordOnLine_;
        layout_.lines.Append({std::move(line_), page});
        line_.clear();
        lineLength_ = 0;
    }

    Layout Builder::Finish() {
        EndLine();
        return std::move(layout_);
    }
}

std::size_t TextLength(std::string_view text) {
    std::size_t offset = 0;
    std::size_t length = 0;
    while (offset < text.size()) {
        Utf8::Read(text, offset);
        ++length;
    }
    return length;
}

std::size_t PageCapacity(PageNumber page, std::size_t pageSize) noexcept {
    if (page == 1)
        return pageSize / 2;
    if (page != 0 && page % 10 == 0)
        return (pageSize / 4) * 3 + (pageSize % 4) * 3 / 4;
    return pageSize;
}

Layout MakeLayout(std::string_view text, std::size_t pageSize, std::size_t lineWidth) {
    if (pageSize < 2)
        throw std::invalid_argument("Размер страницы должен быть не меньше двух символов");
    if (lineWidth == 0 || lineWidth > pageSize / 2)
        throw std::invalid_argument("Ширина строки должна быть от одного символа до половины страницы");
    if (text.substr(0, 3) == "\xef\xbb\xbf")
        text.remove_prefix(3);

    Builder builder(pageSize, lineWidth);
    std::size_t offset = 0;
    std::size_t wordStart = 0;
    std::size_t length = 0;
    while (offset < text.size()) {
        const auto start = offset;
        const char32_t symbol = Utf8::Read(text, offset);
        if (!Utf8::IsSpace(symbol)) {
            if (length == 0)
                wordStart = start;
            ++length;
            continue;
        }
        if (length != 0) {
            builder.AddWord(text.substr(wordStart, start - wordStart), length);
            length = 0;
        }
        if (Utf8::IsLineBreak(symbol))
            builder.EndLine();
    }
    if (length != 0)
        builder.AddWord(text.substr(wordStart), length);
    return builder.Finish();
}
