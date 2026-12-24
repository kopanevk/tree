#pragma once

#include "../containers/DynamicArray.h"
#include "../interfaces/ICollection.h"
#include "../tree/AVLTree.h"
#include <cstddef>
#include <functional>
#include <type_traits>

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

    void ForEach(const std::function<void(const T&)>& action) const;

    template <class U>
    Set<U> Map(const std::function<U(const T&)>& function) const;

    Set Where(const std::function<bool(const T&)>& predicate) const;

    template <class A>
    A Reduce(const std::type_identity_t<std::function<A(const T&, A)>>& function,
             A initial) const;
};

#include "impl/Set.tpp"
