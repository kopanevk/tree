#pragma once

#include "../interfaces/IDictionary.h"
#include "../../../lr1/lib/tree/AVLTree.h"
#include <cstddef>
#include <memory>

template <class K, class V>
class Dictionary : public IDictionary<K, V> {
private:
    using Tree = AVLTree<K, V>;
    Tree tree_;

public:
    using KeyValue = ::KeyValue<K, V>;

    Dictionary() = default;

    void Add(K key, V value) override;
    void Remove(const K& key) override;
    V* Find(const K& key) override;
    const V* Find(const K& key) const override;
    bool ContainsKey(const K& key) const override;
    const V& Get(const K& key) const override;
    std::size_t GetCount() const noexcept override;

    std::unique_ptr<IEnumerator<KeyValue>> GetEnumerator() const override;
};

#include "impl/Dictionary.tpp"
