#pragma once

#include <cstddef>

template <class T, class TKey = T>
class ICollection {
public:
    virtual ~ICollection() = default;

    virtual std::size_t GetCount() const = 0;
    virtual bool Contains(const TKey& key) const = 0;
    virtual const T& Get(std::size_t index) const = 0;
};
