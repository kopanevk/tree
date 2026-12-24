#pragma once

#include "../interfaces/IDictionary.h"
#include "../../../lr1/lib/containers/DynamicArray.h"
#include <cstddef>
#include <functional>
#include <memory>

template <class K, class V, class Hash = std::hash<K>>
class HashTable : public IDictionary<K, V> {
public:
    using KeyValue = ::KeyValue<K, V>;

private:
    struct Node {
        KeyValue data;
        std::size_t hash;
        std::unique_ptr<Node> next;

        Node(KeyValue item, std::size_t hashCode);
    };

    using NodePtr = std::unique_ptr<Node>;
    DynamicArray<NodePtr> buckets_;
    std::size_t minBucketCount_;
    std::size_t count_ = 0;
    Hash hash_;

    static int CheckBucketCount(std::size_t count);
    static int BucketIndex(std::size_t hash, std::size_t bucketCount) noexcept;
    static bool Matches(const Node& node, const K& key, std::size_t hash);

    template <class NodeType>
    NodeType* FindNode(NodeType* node, const K& key, std::size_t hash) const;

    void Rehash(DynamicArray<NodePtr>& replacement) noexcept;
    void Clear() noexcept;

public:
    explicit HashTable(std::size_t bucketCount = 8, Hash hash = {});
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;
    ~HashTable() override;

    void Add(K key, V value) override;
    void Remove(const K& key) override;
    V* Find(const K& key) override;
    const V* Find(const K& key) const override;
    bool ContainsKey(const K& key) const override;
    const V& Get(const K& key) const override;
    std::size_t GetCount() const noexcept override;
    std::size_t GetCapacity() const noexcept;
    std::size_t GetBucketCount() const noexcept;

    std::unique_ptr<IEnumerator<KeyValue>> GetEnumerator() const override;

private:
    class Enumerator : public IEnumerator<KeyValue> {
    private:
        const HashTable& table_;
        std::size_t nextBucket_ = 0;
        const Node* current_ = nullptr;

    public:
        explicit Enumerator(const HashTable& table);

        bool MoveNext() override;
        const KeyValue& GetCurrent() const override;
        void Reset() override;
    };
};

#include "impl/HashTable.tpp"
