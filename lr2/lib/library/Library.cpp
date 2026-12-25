#include "Library.h"
#include <stdexcept>
#include <utility>

int Library::AddBook(Book book) {
    books_.Append(std::move(book));
    return books_.GetSize() - 1;
}

Book& Library::GetBook(int index) {
    return books_[index];
}

const Book& Library::GetBook(int index) const {
    return books_[index];
}

int Library::GetCount() const {
    return books_.GetSize();
}

DynamicArray<Library::SearchResult> Library::Find(const WordKey& key) const {
    if (key.Text().empty())
        throw std::invalid_argument("Введите слово");

    DynamicArray<SearchResult> results;
    for (int i = 0; i < GetCount(); ++i) {
        const Book& book = GetBook(i);
        if (const Pages* pages = book.GetIndex().Find(key))
            results.Append({i, book.GetTitle(), *pages});
    }
    return results;
}
