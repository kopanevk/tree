#pragma once

#include "Book.h"

class Library {
private:
    DynamicArray<Book> books_;

public:
    struct SearchResult {
        int bookIndex;
        std::string title;
        Pages pages;
    };

    int AddBook(Book book);
    Book& GetBook(int index);
    const Book& GetBook(int index) const;
    int GetCount() const;
    DynamicArray<SearchResult> Find(const WordKey& key) const;
};
