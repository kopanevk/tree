#include <limits>
#include <stdexcept>
#include <utility>

template <class K, class V, class Hash>
HashTable<K, V, Hash>::Node::Node(KeyValue item, std::size_t hashCode)
    : data(std::move(item)), hash(hashCode) {
}

template <class K, class V, class Hash>
HashTable<K, V, Hash>::HashTable(std::size_t bucketCount, Hash hash)
    : buckets_(CheckBucketCount(bucketCount)), minBucketCount_(bucketCount),
      hash_(std::move(hash)) {
}

template <class K, class V, class Hash>
HashTable<K, V, Hash>::~HashTable() {
    Clear();
}

template <class K, class V, class Hash>
void HashTable<K, V, Hash>::Add(K key, V value) {
    const std::size_t hash = std::as_const(hash_)(key);
    const std::size_t bucketCount = GetBucketCount();
    if (Node* node = FindNode(buckets_[BucketIndex(hash, bucketCount)].get(), key, hash)) {
        node->data.value = std::move(value);
        return;
    }

    auto node = std::make_unique<Node>(KeyValue{std::move(key), std::move(value)}, hash);
    if (count_ == GetCapacity()) {
        DynamicArray<NodePtr> expanded(CheckBucketCount(bucketCount * 2));
        Rehash(expanded);
    }

    NodePtr& head = buckets_[BucketIndex(hash, GetBucketCount())];
    node->next = std::move(head);
    head = std::move(node);
    ++count_;
}

template <class K, class V, class Hash>
void HashTable<K, V, Hash>::Remove(const K& key) {
    const std::size_t hash = std::as_const(hash_)(key);
    const std::size_t bucketCount = GetBucketCount();
    NodePtr* link = &buckets_[BucketIndex(hash, bucketCount)];
    while (*link && !Matches(**link, key, hash))
        link = &(*link)->next;
    if (!*link)
        throw std::out_of_range("Ключ не найден");

    const bool shrink = bucketCount > minBucketCount_ && count_ - 1 <= bucketCount / 4;
    DynamicArray<NodePtr> replacement(shrink ? static_cast<int>(bucketCount / 2) : 0);

    NodePtr removed = std::move(*link);
    *link = std::move(removed->next);
    --count_;
    if (shrink)
        Rehash(replacement);
}

template <class K, class V, class Hash>
V* HashTable<K, V, Hash>::Find(const K& key) {
    const std::size_t hash = std::as_const(hash_)(key);
    Node* node = FindNode(buckets_[BucketIndex(hash, GetBucketCount())].get(), key, hash);
    return node == nullptr ? nullptr : std::addressof(node->data.value);
}

template <class K, class V, class Hash>
const V* HashTable<K, V, Hash>::Find(const K& key) const {
    const std::size_t hash = hash_(key);
    const Node* head = buckets_[BucketIndex(hash, GetBucketCount())].get();
    const Node* node = FindNode(head, key, hash);
    return node == nullptr ? nullptr : std::addressof(node->data.value);
}

template <class K, class V, class Hash>
bool HashTable<K, V, Hash>::ContainsKey(const K& key) const {
    return Find(key) != nullptr;
}

template <class K, class V, class Hash>
const V& HashTable<K, V, Hash>::Get(const K& key) const {
    const V* value = Find(key);
    if (value == nullptr)
        throw std::out_of_range("Ключ не найден");
    return *value;
}

template <class K, class V, class Hash>
std::size_t HashTable<K, V, Hash>::GetCount() const noexcept {
    return count_;
}

template <class K, class V, class Hash>
std::size_t HashTable<K, V, Hash>::GetCapacity() const noexcept {
    const auto bucketCount = GetBucketCount();
    return bucketCount - (bucketCount + 3) / 4;
}

template <class K, class V, class Hash>
std::size_t HashTable<K, V, Hash>::GetBucketCount() const noexcept {
    return static_cast<std::size_t>(buckets_.GetSize());
}

template <class K, class V, class Hash>
int HashTable<K, V, Hash>::CheckBucketCount(std::size_t count) {
    if (count == 0)
        throw std::invalid_argument("Число корзин должно быть положительным");
    if (count > static_cast<std::size_t>(std::numeric_limits<int>::max()))
        throw std::length_error("Слишком много корзин хеш-таблицы");
    return static_cast<int>(count);
}

template <class K, class V, class Hash>
int HashTable<K, V, Hash>::BucketIndex(std::size_t hash, std::size_t bucketCount) noexcept {
    return static_cast<int>(hash % bucketCount);
}

template <class K, class V, class Hash>
bool HashTable<K, V, Hash>::Matches(const Node& node, const K& key, std::size_t hash) {
    return node.hash == hash && node.data.key == key;
}

template <class K, class V, class Hash>
template <class NodeType>
NodeType* HashTable<K, V, Hash>::FindNode(NodeType* node, const K& key, std::size_t hash) const {
    while (node != nullptr && !Matches(*node, key, hash))
        node = node->next.get();
    return node;
}

template <class K, class V, class Hash>
void HashTable<K, V, Hash>::Rehash(DynamicArray<NodePtr>& replacement) noexcept {
    const auto bucketCount = static_cast<std::size_t>(replacement.GetSize());
    // У каждого узла уже есть хеш. После выделения массива достаточно переместить ссылки.
    for (int i = 0; i < buckets_.GetSize(); ++i) {
        NodePtr& head = buckets_[i];
        while (head) {
            NodePtr node = std::move(head);
            head = std::move(node->next);
            NodePtr& target = replacement[BucketIndex(node->hash, bucketCount)];
            node->next = std::move(target);
            target = std::move(node);
        }
    }
    buckets_.Swap(replacement);
}

template <class K, class V, class Hash>
void HashTable<K, V, Hash>::Clear() noexcept {
    for (int i = 0; i < buckets_.GetSize(); ++i) {
        NodePtr& head = buckets_[i];
        while (head) {
            NodePtr node = std::move(head);
            head = std::move(node->next);
        }
    }
}

template <class K, class V, class Hash>
auto HashTable<K, V, Hash>::GetEnumerator() const -> std::unique_ptr<IEnumerator<KeyValue>> {
    return std::make_unique<Enumerator>(*this);
}

template <class K, class V, class Hash>
HashTable<K, V, Hash>::Enumerator::Enumerator(const HashTable& table)
    : table_(table) {
}

template <class K, class V, class Hash>
bool HashTable<K, V, Hash>::Enumerator::MoveNext() {
    if (current_ != nullptr)
        current_ = current_->next.get();
    while (current_ == nullptr && nextBucket_ < table_.GetBucketCount()) {
        current_ = table_.buckets_[static_cast<int>(nextBucket_)].get();
        ++nextBucket_;
    }
    return current_ != nullptr;
}

template <class K, class V, class Hash>
auto HashTable<K, V, Hash>::Enumerator::GetCurrent() const -> const KeyValue& {
    if (current_ == nullptr)
        throw std::out_of_range("Перечислитель вне диапазона");
    return current_->data;
}

template <class K, class V, class Hash>
void HashTable<K, V, Hash>::Enumerator::Reset() {
    nextBucket_ = 0;
    current_ = nullptr;
}
