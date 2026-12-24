#include "AlphabeticIndex.h"
#include "../../src/text/Utf8.h"
#include "../dictionaries/Dictionary.h"
#include "../dictionaries/HashTable.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace {
    bool IsWordEdge(char32_t symbol) noexcept {
        if (Utf8::IsSpace(symbol))
            return true;
        if (symbol < 0x80) {
            return (symbol >= U'!' && symbol <= U'/') || (symbol >= U':' && symbol <= U'@') ||
                   (symbol >= U'[' && symbol <= char32_t(0x60)) ||
                   (symbol >= U'{' && symbol <= U'~');
        }
        return symbol == U'«' || symbol == U'»' || symbol == U'…' ||
               (symbol >= 0x2010 && symbol <= 0x2015) ||
               (symbol >= 0x2018 && symbol <= 0x201f);
    }

    char32_t Lowercase(char32_t symbol) noexcept {
        if (symbol >= U'A' && symbol <= U'Z')
            return symbol + (U'a' - U'A');
        if (symbol >= U'А' && symbol <= U'Я')
            return symbol + (U'а' - U'А');
        if (symbol == U'Ё')
            return U'ё';
        return symbol;
    }

    char32_t AlphabetRank(char32_t symbol) noexcept {
        // Между рангами е и ж помещается отдельный ранг для ё.
        return symbol == U'ё' ? 2 * U'е' + 1 : 2 * symbol;
    }

    void AppendPages(Pages& pages, const WordOccurrence& occurrence) {
        for (auto page = occurrence.firstPage;; ++page) {
            if (pages.GetSize() == 0 || pages[pages.GetSize() - 1] != page)
                pages.Append(page);
            if (page == occurrence.lastPage)
                return;
        }
    }

    bool SamePages(const Pages& left, const Pages& right) {
        if (left.GetSize() != right.GetSize())
            return false;
        for (int i = 0; i < left.GetSize(); ++i) {
            if (left.Get(i) != right.Get(i))
                return false;
        }
        return true;
    }
}

std::string NormalizeWord(std::string_view word) {
    std::string normalized;
    normalized.reserve(word.size());
    std::size_t offset = 0;
    std::size_t lastLetter = 0;
    while (offset < word.size()) {
        const char32_t symbol = Utf8::Read(word, offset);
        const bool atEdge = IsWordEdge(symbol);
        if (normalized.empty() && atEdge)
            continue;

        Utf8::Append(normalized, Lowercase(symbol));
        if (!atEdge)
            lastLetter = normalized.size();
    }
    normalized.resize(lastLetter);
    return normalized;
}

WordKey::WordKey(std::string_view word)
    : text_(NormalizeWord(word)) {
}

const std::string& WordKey::Text() const noexcept {
    return text_;
}

bool WordKey::operator<(const WordKey& other) const {
    std::size_t left = 0;
    std::size_t right = 0;
    while (left < text_.size() && right < other.text_.size()) {
        const auto first = AlphabetRank(Utf8::Read(text_, left));
        const auto second = AlphabetRank(Utf8::Read(other.text_, right));
        if (first != second)
            return first < second;
    }
    return left == text_.size() && right != other.text_.size();
}

bool WordKey::operator==(const WordKey& other) const noexcept {
    return text_ == other.text_;
}

std::size_t WordHash::operator()(const WordKey& word) const noexcept {
    constexpr std::uint64_t FnvOffset = 14695981039346656037ull;
    constexpr std::uint64_t FnvPrime = 1099511628211ull;
    std::uint64_t hash = FnvOffset;
    for (unsigned char byte : word.Text()) {
        hash ^= byte;
        hash *= FnvPrime;
    }
    return static_cast<std::size_t>(hash);
}

AlphabeticIndex::AlphabeticIndex(IndexKind kind) : kind_(kind) {
    if (kind != IndexKind::Tree && kind != IndexKind::Hash)
        throw std::invalid_argument("Неизвестный тип указателя");
}

void AlphabeticIndex::Build(const Layout& layout) {
    if (GetCount() != 0)
        throw std::invalid_argument("Для построения нужен пустой указатель");

    std::unique_ptr<IDictionary<WordKey, Pages>> dictionary;
    if (kind_ == IndexKind::Tree)
        dictionary = std::make_unique<Dictionary<WordKey, Pages>>();
    else
        dictionary = std::make_unique<HashTable<WordKey, Pages, WordHash>>();

    PageNumber previousPage = 0;
    for (const auto& occurrence : layout.words) {
        if (occurrence.firstPage == 0 || occurrence.firstPage > occurrence.lastPage ||
            occurrence.lastPage > layout.pageCount || occurrence.firstPage < previousPage)
            throw std::invalid_argument("Некорректные страницы слова");
        previousPage = occurrence.lastPage;

        WordKey key(occurrence.word);
        if (key.Text().empty())
            continue;

        if (Pages* pages = dictionary->Find(key)) {
            AppendPages(*pages, occurrence);
        } else {
            Pages firstPages;
            AppendPages(firstPages, occurrence);
            dictionary->Add(std::move(key), std::move(firstPages));
        }
    }
    dictionary_ = std::move(dictionary);
}

std::size_t AlphabeticIndex::GetCount() const noexcept {
    return dictionary_ ? dictionary_->GetCount() : 0;
}

const Pages* AlphabeticIndex::Find(std::string_view word) const {
    return Find(WordKey(word));
}

const Pages* AlphabeticIndex::Find(const WordKey& key) const {
    return dictionary_ ? std::as_const(*dictionary_).Find(key) : nullptr;
}

AlphabeticIndex::Entries AlphabeticIndex::GetSortedEntries() const {
    if (GetCount() == 0)
        return {};
    // Уникальных ключей не больше, чем слов в DynamicArray раскладки.
    Entries entries(static_cast<int>(GetCount()));
    auto enumerator = dictionary_->GetEnumerator();
    int i = 0;
    while (enumerator->MoveNext())
        entries[i++] = std::addressof(enumerator->GetCurrent());

    auto byKey = [](const KeyValue* left, const KeyValue* right) {
        return left->key < right->key;
    };
    if (!std::is_sorted(entries.begin(), entries.end(), byKey))
        std::sort(entries.begin(), entries.end(), byKey);
    return entries;
}

bool SameEntries(const AlphabeticIndex::Entries& left, const AlphabeticIndex::Entries& right) {
    if (left.GetSize() != right.GetSize())
        return false;
    for (int i = 0; i < left.GetSize(); ++i) {
        if (!(left[i]->key == right[i]->key) || !SamePages(left[i]->value, right[i]->value))
            return false;
    }
    return true;
}

std::string PagesText(const Pages& pages) {
    std::string result;
    for (int i = 0; i < pages.GetSize(); ++i) {
        if (i != 0)
            result += ", ";
        result += std::to_string(pages.Get(i));
    }
    return result;
}
