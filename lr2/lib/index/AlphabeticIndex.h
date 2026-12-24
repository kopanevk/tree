#pragma once

#include "../../src/text/TextLayout.h"
#include "../../../lr1/lib/containers/DynamicArray.h"
#include "../interfaces/IDictionary.h"
#include <memory>

class WordKey {
public:
    WordKey() = default;
    explicit WordKey(std::string_view word);

    const std::string& Text() const noexcept;
    bool operator<(const WordKey& other) const;
    bool operator==(const WordKey& other) const noexcept;

private:
    std::string text_;
};

struct WordHash {
    std::size_t operator()(const WordKey& word) const noexcept;
};

enum class IndexKind { Tree, Hash };

using Pages = DynamicArray<PageNumber>;

class AlphabeticIndex {
private:
    IndexKind kind_;
    std::unique_ptr<IDictionary<WordKey, Pages>> dictionary_;

public:
    using KeyValue = ::KeyValue<WordKey, Pages>;
    using Entries = DynamicArray<const KeyValue*>;

    explicit AlphabeticIndex(IndexKind kind);
    void Build(const Layout& layout);
    std::size_t GetCount() const noexcept;

    // Найденные страницы и записи принадлежат указателю.
    const Pages* Find(std::string_view word) const;
    const Pages* Find(const WordKey& key) const;
    Entries GetSortedEntries() const;
};

std::string NormalizeWord(std::string_view word);
bool SameEntries(const AlphabeticIndex::Entries& left, const AlphabeticIndex::Entries& right);
std::string PagesText(const Pages& pages);
