#include <stdexcept>
#include <utility>

template <class K, class V>
void Dictionary<K, V>::Add(K key, V value) {
    if (V* current = Find(key)) {
        *current = std::move(value);
        return;
    }
    tree_.Insert(std::move(key), std::move(value));
}

template <class K, class V>
void Dictionary<K, V>::Remove(const K& key) {
    if (!tree_.Remove(key))
        throw std::out_of_range("Ключ не найден");
}

template <class K, class V>
V* Dictionary<K, V>::Find(const K& key) {
    return tree_.Find(key);
}

template <class K, class V>
const V* Dictionary<K, V>::Find(const K& key) const {
    return tree_.Find(key);
}

template <class K, class V>
bool Dictionary<K, V>::ContainsKey(const K& key) const {
    return tree_.Contains(key);
}

template <class K, class V>
const V& Dictionary<K, V>::Get(const K& key) const {
    const V* value = Find(key);
    if (value == nullptr)
        throw std::out_of_range("Ключ не найден");
    return *value;
}

template <class K, class V>
std::size_t Dictionary<K, V>::GetCount() const noexcept {
    return tree_.GetCount();
}

template <class K, class V>
auto Dictionary<K, V>::GetEnumerator() const -> std::unique_ptr<IEnumerator<KeyValue>> {
    return tree_.GetEnumerator();
}
