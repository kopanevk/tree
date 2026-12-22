#pragma once

#include <cstddef>

template <class T, class TKey = T>
class ICollection {
public:
    virtual ~ICollection() = default;

    virtual bool Insert(T item) = 0;
    virtual bool Remove(const TKey& key) = 0;
    virtual bool Contains(const TKey& key) const = 0;
    virtual std::size_t GetCount() const = 0;
};
