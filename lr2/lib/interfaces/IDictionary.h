#pragma once

#include "../../../lr1/lib/KeyValue.h"
#include "../../../lr1/lib/interfaces/IEnumerator.h"
#include <cstddef>
#include <memory>

template <class K, class V>
class IDictionary {
public:
    using KeyValue = ::KeyValue<K, V>;

    virtual ~IDictionary() = default;

    virtual void Add(K key, V value) = 0;
    virtual void Remove(const K& key) = 0;
    virtual V* Find(const K& key) = 0;
    virtual const V* Find(const K& key) const = 0;
    virtual bool ContainsKey(const K& key) const = 0;
    virtual const V& Get(const K& key) const = 0;
    virtual std::size_t GetCount() const noexcept = 0;

    virtual std::unique_ptr<IEnumerator<KeyValue>> GetEnumerator() const = 0;
};
