#pragma once

#include "../containers/DynamicArray.h"
#include "../interfaces/ICollection.h"
#include "../tree/AVLTree.h"
#include <cstddef>

template <class T>
class Set : public ICollection<T> {
private:
    struct EmptyValue {};

    using Tree = AVLTree<T, EmptyValue>;
    Tree tree_;

    explicit Set(Tree tree);

public:
    Set() = default;
    explicit Set(const DynamicArray<T>& items);

    bool Insert(T value) override;
    bool Remove(const T& value) override;
    bool Contains(const T& value) const override;
    std::size_t GetCount() const noexcept override;

    Set Union(const Set& other) const;
    Set Intersection(const Set& other) const;
    Set Difference(const Set& other) const;
    bool IsSubsetOf(const Set& other) const;
    bool operator==(const Set& other) const;
    bool operator!=(const Set& other) const;

    template <class Action>
    void ForEach(Action action) const;

    template <class Function>
    auto Map(Function function) const;

    template <class Predicate>
    Set Where(Predicate predicate) const;

    template <class Accumulator, class Function>
    Accumulator Reduce(Function function, Accumulator initial) const;
};

#include "impl/Set.tpp"
