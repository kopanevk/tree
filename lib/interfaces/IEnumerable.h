#pragma once

#include "IEnumerator.h"
#include <memory>

template <class T>
class IEnumerable {
public:
    virtual ~IEnumerable() = default;

    virtual std::unique_ptr<IEnumerator<T>> GetEnumerator() const = 0;
};
