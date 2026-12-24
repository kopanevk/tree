#pragma once

#include <cstddef>

template <class T>
class ICollection {
public:
    virtual ~ICollection() = default;

    virtual bool Insert(T item) = 0;
    virtual bool Remove(const T& item) = 0;
    virtual bool Contains(const T& item) const = 0;
    virtual std::size_t GetCount() const = 0;
};
