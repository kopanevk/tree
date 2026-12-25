#pragma once

#include "../index/WordPageIndex.h"

struct Options {
    std::size_t pageSize = 400;
    std::size_t lineWidth = 60;
    IndexKind kind = IndexKind::Tree;
};

class Book {
private:
    std::string title_;
    std::string text_;
    Options options_;
    Layout layout_;
    WordPageIndex index_{options_.kind};

public:
    Book() = default;
    Book(std::string title, std::string text, Options options = {});

    const std::string& GetTitle() const noexcept;
    const std::string& GetText() const noexcept;
    const Options& GetOptions() const noexcept;
    const Layout& GetLayout() const noexcept;
    const WordPageIndex& GetIndex() const noexcept;

    void SetText(std::string text);
    void SetOptions(Options options);
};
