#include <stdexcept>
#include <type_traits>

template <class K, class V>
AVLTree<K, V>::AVLTree(const AVLTree& other)
    : root_(Clone(other.root_.get())) {
}

template <class K, class V>
AVLTree<K, V>& AVLTree<K, V>::operator=(const AVLTree& other) {
    if (this != &other)
        root_ = Clone(other.root_.get());
    return *this;
}

template <class K, class V>
int AVLTree<K, V>::Height(const Node* node) noexcept {
    return node == nullptr ? 0 : node->height;
}

template <class K, class V>
int AVLTree<K, V>::HeightFromChildren(int leftHeight, int rightHeight) noexcept {
    return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
}

template <class K, class V>
std::size_t AVLTree<K, V>::Size(const Node* node) noexcept {
    return node == nullptr ? 0 : node->size;
}

template <class K, class V>
int AVLTree<K, V>::Balance(const Node& node) noexcept {
    return Height(node.left.get()) - Height(node.right.get());
}

template <class K, class V>
void AVLTree<K, V>::Update(Node& node) noexcept {
    node.height = HeightFromChildren(Height(node.left.get()), Height(node.right.get()));
    node.size = 1 + Size(node.left.get()) + Size(node.right.get());
}

template <class K, class V>
void AVLTree<K, V>::RotateLeft(NodePtr& node) noexcept {
    NodePtr root = std::move(node->right);
    node->right = std::move(root->left);
    Update(*node);
    root->left = std::move(node);
    Update(*root);
    node = std::move(root);
}

template <class K, class V>
void AVLTree<K, V>::RotateRight(NodePtr& node) noexcept {
    NodePtr root = std::move(node->left);
    node->left = std::move(root->right);
    Update(*node);
    root->right = std::move(node);
    Update(*root);
    node = std::move(root);
}

template <class K, class V>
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

template <class K, class V>
bool AVLTree<K, V>::Insert(K key, V value) {
    return Insert({std::move(key), std::move(value)});
}

template <class K, class V>
bool AVLTree<K, V>::Insert(Entry entry) {
    return InsertInto(root_, entry);
}

template <class K, class V>
bool AVLTree<K, V>::InsertInto(NodePtr& node, Entry& item) {
    if (!node) {
        node = std::make_unique<Node>(Node{std::move(item)});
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

template <class K, class V>
bool AVLTree<K, V>::Remove(const K& key) {
    return RemoveFrom(root_, key);
}

template <class K, class V>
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

template <class K, class V>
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

template <class K, class V>
const V* AVLTree<K, V>::Find(const K& key) const {
    const Node* node = FindNode(key);
    return node == nullptr ? nullptr : std::addressof(node->data.value);
}

template <class K, class V>
bool AVLTree<K, V>::Contains(const K& key) const {
    return FindNode(key) != nullptr;
}

template <class K, class V>
const typename AVLTree<K, V>::Node* AVLTree<K, V>::FindNode(const K& key) const {
    const Node* node = root_.get();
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

template <class K, class V>
std::size_t AVLTree<K, V>::GetCount() const noexcept {
    return Size(root_.get());
}

template <class K, class V>
int AVLTree<K, V>::GetHeight() const noexcept {
    return Height(root_.get());
}

template <class K, class V>
const typename AVLTree<K, V>::Entry& AVLTree<K, V>::Get(std::size_t index) const {
    if (index >= GetCount())
        throw std::out_of_range("Позиция за пределами дерева");

    const Node* node = root_.get();
    for (;;) {
        std::size_t leftSize = Size(node->left.get());
        if (index == leftSize)
            return node->data;
        if (index < leftSize) {
            node = node->left.get();
        } else {
            index -= leftSize + 1;
            node = node->right.get();
        }
    }
}

// Обход ЛКП: левое поддерево, корень, правое поддерево.

template <class K, class V>
AVLTree<K, V>::TreeEnumerator::TreeEnumerator(const Node* root)
    : root_(root), stack_(Height(root)) {
    Reset();
}

template <class K, class V>
void AVLTree<K, V>::TreeEnumerator::PushLeft(const Node* node, int depth) {
    while (node != nullptr) {
        stack_[count_++] = {node, depth};
        node = node->left.get();
        ++depth;
    }
}

template <class K, class V>
bool AVLTree<K, V>::TreeEnumerator::MoveNext() {
    if (count_ == 0) {
        current_ = {};
        return false;
    }

    current_ = stack_[--count_];
    PushLeft(current_.node->right.get(), current_.depth + 1);
    return true;
}

template <class K, class V>
auto AVLTree<K, V>::TreeEnumerator::GetCurrent() const -> const Entry& {
    if (current_.node == nullptr)
        throw std::out_of_range("Перечислитель вне диапазона");
    return current_.node->data;
}

template <class K, class V>
void AVLTree<K, V>::TreeEnumerator::Reset() {
    current_ = {};
    count_ = 0;
    PushLeft(root_, 0);
}

template <class K, class V>
auto AVLTree<K, V>::GetEnumerator() const -> std::unique_ptr<IEnumerator<Entry>> {
    return std::make_unique<TreeEnumerator>(root_.get());
}

template <class K, class V>
template <class Function>
void AVLTree<K, V>::ForEach(Function function) const {
    TreeEnumerator iterator(root_.get());
    while (iterator.MoveNext()) {
        if constexpr (std::is_invocable_v<Function&, const Entry&>)
            function(iterator.GetCurrent());
        else
            function(iterator.GetCurrent(), iterator.GetDepth());
    }
}

template <class K, class V>
bool AVLTree<K, V>::SameKey(const K& left, const K& right) {
    return !(left < right) && !(right < left);
}

template <class K, class V>
bool AVLTree<K, V>::SameShape(const Node* left, const Node* right) const {
    if (left == nullptr || right == nullptr)
        return left == right;
    return SameKey(left->data.key, right->data.key) &&
           SameShape(left->left.get(), right->left.get()) &&
           SameShape(left->right.get(), right->right.get());
}

template <class K, class V>
typename AVLTree<K, V>::NodePtr AVLTree<K, V>::Clone(const Node* node) {
    if (node == nullptr)
        return nullptr;
    NodePtr copy = std::make_unique<Node>(Node{node->data});
    copy->left = Clone(node->left.get());
    copy->right = Clone(node->right.get());
    Update(*copy);
    return copy;
}

template <class K, class V>
AVLTree<K, V> AVLTree<K, V>::GetSubtree(const K& key) const {
    const Node* node = FindNode(key);
    if (node == nullptr)
        throw std::out_of_range("Корень поддерева не найден");
    AVLTree result;
    result.root_ = Clone(node);
    return result;
}

template <class K, class V>
bool AVLTree<K, V>::ContainsSubtree(const AVLTree& other) const {
    if (!other.root_)
        return true;
    return SameShape(FindNode(other.root_->data.key), other.root_.get());
}

template <class K, class V>
bool AVLTree<K, V>::IsWithin(const K& key, const K* lower, const K* upper) const {
    return (lower == nullptr || *lower < key) &&
           (upper == nullptr || key < *upper);
}

template <class K, class V>
bool AVLTree<K, V>::IsValid(const Node* node, const K* lower, const K* upper) const {
    if (node == nullptr)
        return true;
    int balance = Balance(*node);
    return IsWithin(node->data.key, lower, upper) &&
           node->height == HeightFromChildren(Height(node->left.get()), Height(node->right.get())) &&
           node->size == 1 + Size(node->left.get()) + Size(node->right.get()) &&
           balance >= -1 && balance <= 1 &&
           IsValid(node->left.get(), lower, std::addressof(node->data.key)) &&
           IsValid(node->right.get(), std::addressof(node->data.key), upper);
}

template <class K, class V>
bool AVLTree<K, V>::CheckInvariants() const {
    return IsValid(root_.get(), nullptr, nullptr);
}

template <class K, class V>
template <class Function>
AVLTree<K, V> AVLTree<K, V>::Map(Function function) const {
    AVLTree result;
    ForEach([&](const Entry& item) { result.Insert(function(item)); });
    return result;
}

template <class K, class V>
template <class Predicate>
AVLTree<K, V> AVLTree<K, V>::Where(Predicate predicate) const {
    AVLTree result;
    ForEach([&](const Entry& item) {
        if (predicate(item))
            result.Insert(item);
    });
    return result;
}

template <class K, class V>
template <class Accumulator, class Function>
Accumulator AVLTree<K, V>::Reduce(Function function, Accumulator initial) const {
    ForEach([&](const Entry& item) {
        initial = function(item, std::move(initial));
    });
    return initial;
}

template <class K, class V>
bool AVLTree<K, V>::operator==(const AVLTree& other) const {
    if (GetCount() != other.GetCount())
        return false;

    TreeEnumerator left(root_.get());
    TreeEnumerator right(other.root_.get());
    while (left.MoveNext() && right.MoveNext()) {
        if (!SameKey(left.GetCurrent().key, right.GetCurrent().key))
            return false;
    }
    return true;
}

template <class K, class V>
bool AVLTree<K, V>::operator!=(const AVLTree& other) const {
    return !(*this == other);
}

template <class K, class V>
AVLTree<K, V> AVLTree<K, V>::operator+(const AVLTree& other) const {
    AVLTree result(*this);
    other.ForEach([&](const Entry& item) { result.Insert(item); });
    return result;
}

// Построение дерева по связям «узел–родитель».

template <class K, class V>
AVLTree<K, V> AVLTree<K, V>::FromPairs(const DynamicArray<ParentPair>& pairs) {
    AVLTree tree;
    if (pairs.GetSize() == 0)
        return tree;

    DynamicArray<ImportLinks> links(pairs.GetSize());
    for (int i = 0; i < links.GetSize(); ++i)
        links[i] = {NoNode, NoNode, 0};

    int root = tree.LinkPairs(pairs, links);
    tree.CheckLinks(pairs, links, root);
    tree.root_ = BuildFromLinks(pairs, links, root);
    return tree;
}

template <class K, class V>
int AVLTree<K, V>::LinkPairs(const DynamicArray<ParentPair>& pairs,
                            DynamicArray<ImportLinks>& links) const {
    AVLTree<K, int> index;
    for (int i = 0; i < pairs.GetSize(); ++i) {
        if (!index.Insert(pairs[i].entry.key, i))
            throw std::invalid_argument("Повторяющийся ключ узла");
    }

    int root = NoNode;
    for (int i = 0; i < pairs.GetSize(); ++i) {
        const ParentPair& pair = pairs[i];
        if (!pair.parentKey) {
            if (root != NoNode)
                throw std::invalid_argument("Указано несколько корней");
            root = i;
            continue;
        }

        const int* parent = index.Find(*pair.parentKey);
        if (parent == nullptr)
            throw std::invalid_argument("Родитель отсутствует в списке");
        if (*parent == i)
            throw std::invalid_argument("Узел указан собственным родителем");

        ImportLinks& parentLinks = links[*parent];
        int& child = pair.entry.key < pairs[*parent].entry.key ? parentLinks.left : parentLinks.right;
        if (child != NoNode)
            throw std::invalid_argument("У родителя два потомка с одной стороны");
        child = i;
    }
    if (root == NoNode)
        throw std::invalid_argument("В списке отсутствует корень");
    return root;
}

template <class K, class V>
void AVLTree<K, V>::CheckLinks(const DynamicArray<ParentPair>& pairs,
                              DynamicArray<ImportLinks>& links, int root) const {
    struct Pending {
        int index;
        const K* lower;
        const K* upper;
    };

    // Дети добавляются после родителей, поэтому обратный проход считает высоты снизу вверх.
    DynamicArray<Pending> order(pairs.GetSize());
    order[0] = {root, nullptr, nullptr};
    int count = 1;
    for (int i = 0; i < count; ++i) {
        const Pending& pending = order[i];
        const K* key = std::addressof(pairs[pending.index].entry.key);
        if (!IsWithin(*key, pending.lower, pending.upper))
            throw std::invalid_argument("Нарушен порядок ключей в дереве");

        const ImportLinks& children = links[pending.index];
        if (children.left != NoNode)
            order[count++] = {children.left, pending.lower, key};
        if (children.right != NoNode)
            order[count++] = {children.right, key, pending.upper};
    }
    // Каждый узел, кроме корня, задан один раз с одним родителем. Цикл находится вне корня.
    if (count != pairs.GetSize())
        throw std::invalid_argument("В списке есть узлы вне дерева корня");

    for (int i = count - 1; i >= 0; --i) {
        ImportLinks& children = links[order[i].index];
        int left = children.left == NoNode ? 0 : links[children.left].height;
        int right = children.right == NoNode ? 0 : links[children.right].height;
        if (left - right > 1 || right - left > 1)
            throw std::invalid_argument("Нарушен AVL-баланс");
        children.height = HeightFromChildren(left, right);
    }
}

template <class K, class V>
typename AVLTree<K, V>::NodePtr AVLTree<K, V>::BuildFromLinks(
    const DynamicArray<ParentPair>& pairs, const DynamicArray<ImportLinks>& links, int index) {
    if (index == NoNode)
        return nullptr;
    NodePtr node = std::make_unique<Node>(Node{pairs[index].entry});
    node->left = BuildFromLinks(pairs, links, links[index].left);
    node->right = BuildFromLinks(pairs, links, links[index].right);
    Update(*node);
    return node;
}
