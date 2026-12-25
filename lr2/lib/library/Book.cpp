#include "Book.h"
#include <utility>

Book::Book(std::string title, std::string text, Options options)
    : title_(std::move(title)), text_(std::move(text)), options_(options),
      layout_(MakeLayout(text_, options.pageSize, options.lineWidth)) {
    index_.Build(layout_);
}

const std::string& Book::GetTitle() const noexcept {
    return title_;
}

const std::string& Book::GetText() const noexcept {
    return text_;
}

const Options& Book::GetOptions() const noexcept {
    return options_;
}

const Layout& Book::GetLayout() const noexcept {
    return layout_;
}

const WordPageIndex& Book::GetIndex() const noexcept {
    return index_;
}

void Book::SetText(std::string text) {
    *this = Book(title_, std::move(text), options_);
}

void Book::SetOptions(Options options) {
    const bool resize = options.pageSize != options_.pageSize || options.lineWidth != options_.lineWidth;
    if (!resize && options.kind == options_.kind)
        return;

    WordPageIndex index(options.kind);
    if (resize) {
        Layout layout = MakeLayout(text_, options.pageSize, options.lineWidth);
        index.Build(layout);
        layout_ = std::move(layout);
    } else {
        index.Build(layout_);
    }
    index_ = std::move(index);
    options_ = options;
}
