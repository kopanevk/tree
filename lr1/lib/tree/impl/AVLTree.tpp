#include <algorithm>
#include <stdexcept>

template <LessComparableKey K, class V>
AVLTree<K, V>::AVLTree(const AVLTree& other) {
    root_ = Clone(other.root_.get(), count_);
}

template <LessComparableKey K, class V>
AVLTree<K, V>::AVLTree(AVLTree&& other) noexcept
    : root_(std::move(other.root_)), count_(std::exchange(other.count_, 0)) {
}

template <LessComparableKey K, class V>
AVLTree<K, V>& AVLTree<K, V>::operator=(const AVLTree& other) {
    if (this != &other)
        *this = AVLTree(other);
    return *this;
}

template <LessComparableKey K, class V>
AVLTree<K, V>& AVLTree<K, V>::operator=(AVLTree&& other) noexcept {
    if (this != &other) {
        root_ = std::move(other.root_);
        count_ = std::exchange(other.count_, 0);
    }
    return *this;
}

template <LessComparableKey K, class V>
int AVLTree<K, V>::Height(const Node* node) noexcept {
    return node == nullptr ? 0 : node->height;
}

template <LessComparableKey K, class V>
int AVLTree<K, V>::Balance(const Node& node) noexcept {
    return Height(node.left.get()) - Height(node.right.get());
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::Update(Node& node) noexcept {
    node.height = 1 + std::max(Height(node.left.get()), Height(node.right.get()));
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::RotateLeft(NodePtr& node) noexcept {
    NodePtr root = std::move(node->right);
    node->right = std::move(root->left);
    Update(*node);
    root->left = std::move(node);
    Update(*root);
    node = std::move(root);
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::RotateRight(NodePtr& node) noexcept {
    NodePtr root = std::move(node->left);
    node->left = std::move(root->right);
    Update(*node);
    root->right = std::move(node);
    Update(*root);
    node = std::move(root);
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::Rebalance(NodePtr& node) noexcept {
    Update(*node);
    int balance = Balance(*node);
    if (balance > 1) {
        if (Balance(*node->left) < 0)
            RotateLeft(node->left);
        RotateRight(node);
    } else if (balance < -1) {
        if (Balance(*node->right) > 0)
            RotateRight(node->right);
        RotateLeft(node);
    }
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::Insert(K key, V value) {
    KeyValue entry{std::move(key), std::move(value)};
    if (!InsertInto(root_, entry))
        return false;
    ++count_;
    return true;
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::InsertInto(NodePtr& node, KeyValue& item) {
    if (!node) {
        node = std::make_unique<Node>(std::move(item));
        return true;
    }

    bool inserted;
    if (item.key < node->data.key)
        inserted = InsertInto(node->left, item);
    else if (node->data.key < item.key)
        inserted = InsertInto(node->right, item);
    else
        return false;

    if (inserted)
        Rebalance(node);
    return inserted;
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::Remove(const K& key) {
    if (!RemoveFrom(root_, key))
        return false;
    --count_;
    return true;
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::RemoveFrom(NodePtr& node, const K& key) {
    if (!node)
        return false;

    bool removed = true;
    if (key < node->data.key) {
        removed = RemoveFrom(node->left, key);
    } else if (node->data.key < key) {
        removed = RemoveFrom(node->right, key);
    } else {
        NodePtr old = std::move(node);
        if (!old->left) {
            node = std::move(old->right);
        } else if (!old->right) {
            node = std::move(old->left);
        } else {
            node = DetachMin(old->right);
            node->left = std::move(old->left);
            node->right = std::move(old->right);
        }
    }

    if (removed && node)
        Rebalance(node);
    return removed;
}

template <LessComparableKey K, class V>
typename AVLTree<K, V>::NodePtr AVLTree<K, V>::DetachMin(NodePtr& node) noexcept {
    if (!node->left) {
        NodePtr minimum = std::move(node);
        node = std::move(minimum->right);
        return minimum;
    }
    NodePtr minimum = DetachMin(node->left);
    Rebalance(node);
    return minimum;
}

template <LessComparableKey K, class V>
V* AVLTree<K, V>::Find(const K& key) {
    Node* node = FindNode(key);
    return node == nullptr ? nullptr : std::addressof(node->data.value);
}

template <LessComparableKey K, class V>
const V* AVLTree<K, V>::Find(const K& key) const {
    const Node* node = FindNode(key);
    return node == nullptr ? nullptr : std::addressof(node->data.value);
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::Contains(const K& key) const {
    return FindNode(key) != nullptr;
}

template <LessComparableKey K, class V>
typename AVLTree<K, V>::Node* AVLTree<K, V>::FindNode(const K& key) const {
    Node* node = root_.get();
    while (node != nullptr) {
        if (key < node->data.key)
            node = node->left.get();
        else if (node->data.key < key)
            node = node->right.get();
        else
            return node;
    }
    return nullptr;
}

template <LessComparableKey K, class V>
std::size_t AVLTree<K, V>::GetCount() const noexcept {
    return count_;
}

template <LessComparableKey K, class V>
int AVLTree<K, V>::GetHeight() const noexcept {
    return Height(root_.get());
}

// Обход ЛКП: левое поддерево, корень, правое поддерево.

template <LessComparableKey K, class V>
AVLTree<K, V>::TreeEnumerator::TreeEnumerator(const Node* root)
    : root_(root), stack_(Height(root)) {
    Reset();
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::TreeEnumerator::PushLeft(const Node* node, int depth) {
    while (node != nullptr) {
        stack_[stackSize_++] = {node, depth};
        node = node->left.get();
        ++depth;
    }
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::TreeEnumerator::MoveNext() {
    if (stackSize_ == 0) {
        current_ = {};
        return false;
    }

    current_ = stack_[--stackSize_];
    PushLeft(current_.node->right.get(), current_.depth + 1);
    return true;
}

template <LessComparableKey K, class V>
auto AVLTree<K, V>::TreeEnumerator::GetCurrent() const -> const KeyValue& {
    if (current_.node == nullptr)
        throw std::out_of_range("Перечислитель вне диапазона");
    return current_.node->data;
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::TreeEnumerator::Reset() {
    current_ = {};
    stackSize_ = 0;
    PushLeft(root_, 0);
}

template <LessComparableKey K, class V>
auto AVLTree<K, V>::GetEnumerator() const -> std::unique_ptr<IEnumerator<KeyValue>> {
    return std::make_unique<TreeEnumerator>(root_.get());
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::ForEach(const std::function<void(const KeyValue&)>& action) const {
    TreeEnumerator iterator(root_.get());
    while (iterator.MoveNext())
        action(iterator.GetCurrent());
}

template <LessComparableKey K, class V>
void AVLTree<K, V>::ForEach(const std::function<void(const KeyValue&, int)>& action) const {
    TreeEnumerator iterator(root_.get());
    while (iterator.MoveNext())
        action(iterator.GetCurrent(), iterator.GetDepth());
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::SameKey(const K& left, const K& right) {
    return !(left < right) && !(right < left);
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::SameShape(const Node* left, const Node* right) const {
    if (left == nullptr || right == nullptr)
        return left == right;
    return SameKey(left->data.key, right->data.key) &&
           SameShape(left->left.get(), right->left.get()) &&
           SameShape(left->right.get(), right->right.get());
}

template <LessComparableKey K, class V>
typename AVLTree<K, V>::NodePtr AVLTree<K, V>::Clone(const Node* node, std::size_t& count) {
    if (node == nullptr)
        return nullptr;
    NodePtr copy = std::make_unique<Node>(node->data);
    copy->left = Clone(node->left.get(), count);
    copy->right = Clone(node->right.get(), count);
    Update(*copy);
    ++count;
    return copy;
}

template <LessComparableKey K, class V>
AVLTree<K, V> AVLTree<K, V>::GetSubtree(const K& key) const {
    const Node* node = FindNode(key);
    if (node == nullptr)
        throw std::out_of_range("Корень поддерева не найден");
    AVLTree result;
    result.root_ = Clone(node, result.count_);
    return result;
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::ContainsSubtree(const AVLTree& other) const {
    if (!other.root_)
        return true;
    return SameShape(FindNode(other.root_->data.key), other.root_.get());
}

template <LessComparableKey K, class V>
AVLTree<K, V> AVLTree<K, V>::Map(const std::function<KeyValue(const KeyValue&)>& function) const {
    AVLTree result;
    ForEach([&](const KeyValue& item) {
        KeyValue mapped = function(item);
        result.Insert(std::move(mapped.key), std::move(mapped.value));
    });
    return result;
}

template <LessComparableKey K, class V>
AVLTree<K, V> AVLTree<K, V>::Where(const std::function<bool(const KeyValue&)>& predicate) const {
    AVLTree result;
    ForEach([&](const KeyValue& item) {
        if (predicate(item))
            result.Insert(item.key, item.value);
    });
    return result;
}

template <LessComparableKey K, class V>
template <class A>
A AVLTree<K, V>::Reduce(const std::type_identity_t<std::function<A(const KeyValue&, A)>>& function,
                        A initial) const {
    ForEach([&](const KeyValue& item) {
        initial = function(item, std::move(initial));
    });
    return initial;
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::operator==(const AVLTree& other) const {
    if (GetCount() != other.GetCount())
        return false;

    TreeEnumerator left(root_.get());
    TreeEnumerator right(other.root_.get());
    // Размеры равны, поэтому на каждый узел слева есть узел справа.
    while (left.MoveNext()) {
        right.MoveNext();
        if (!SameKey(left.GetCurrent().key, right.GetCurrent().key))
            return false;
    }
    return true;
}

template <LessComparableKey K, class V>
bool AVLTree<K, V>::operator!=(const AVLTree& other) const {
    return !(*this == other);
}

template <LessComparableKey K, class V>
AVLTree<K, V> AVLTree<K, V>::operator+(const AVLTree& other) const {
    AVLTree result(*this);
    other.ForEach([&](const KeyValue& item) { result.Insert(item.key, item.value); });
    return result;
}
