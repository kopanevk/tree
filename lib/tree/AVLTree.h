#pragma once

#include "../containers/DynamicArray.h"
#include "../interfaces/ICollection.h"
#include "../interfaces/IEnumerable.h"
#include "../interfaces/IEnumerator.h"
#include <concepts>
#include <cstddef>
#include <memory>
#include <utility>

template <class K, class V>
struct KeyValue {
    K key;
    V value;
};

template <class K>
concept LessComparableKey = requires(const K& a, const K& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <LessComparableKey K, class V>
class AVLTree : public ICollection<KeyValue<K, V>, K>,
                public IEnumerable<KeyValue<K, V>> {
public:
    using Entry = KeyValue<K, V>;

private:
    struct Node {
        Entry data;
        int height = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    using NodePtr = std::unique_ptr<Node>;
    NodePtr root_;
    std::size_t count_ = 0;

    bool InsertInto(NodePtr& node, Entry& item);
    bool RemoveFrom(NodePtr& node, const K& key);
    const Node* FindNode(const K& key) const;
    static bool SameKey(const K& left, const K& right);
    bool SameShape(const Node* left, const Node* right) const;

    static int Height(const Node* node) noexcept;
    static int HeightFromChildren(int leftHeight, int rightHeight) noexcept;
    static int Balance(const Node& node) noexcept;
    static void Update(Node& node) noexcept;
    static void RotateLeft(NodePtr& node) noexcept;
    static void RotateRight(NodePtr& node) noexcept;
    static void Rebalance(NodePtr& node) noexcept;
    static NodePtr DetachMin(NodePtr& node) noexcept;
    static NodePtr Clone(const Node* node, std::size_t& count);

public:
    AVLTree() = default;
    AVLTree(const AVLTree& other);
    AVLTree(AVLTree&& other) noexcept;
    AVLTree& operator=(const AVLTree& other);
    AVLTree& operator=(AVLTree&& other) noexcept;

    bool Insert(K key, V value);
    bool Insert(Entry entry) override;
    bool Remove(const K& key) override;
    const V* Find(const K& key) const;
    bool Contains(const K& key) const override;

    std::size_t GetCount() const noexcept override;
    int GetHeight() const noexcept;

    std::unique_ptr<IEnumerator<Entry>> GetEnumerator() const override;

    // ЛКП. Обработчик принимает запись и, при необходимости, глубину узла.
    template <class Function>
    void ForEach(Function function) const;

    template <class Function>
    AVLTree Map(Function function) const;
    template <class Predicate>
    AVLTree Where(Predicate predicate) const;
    template <class Accumulator, class Function>
    Accumulator Reduce(Function function, Accumulator initial) const;

    AVLTree GetSubtree(const K& key) const;
    bool ContainsSubtree(const AVLTree& other) const;

    bool operator==(const AVLTree& other) const;
    bool operator!=(const AVLTree& other) const;
    AVLTree operator+(const AVLTree& other) const;

private:
    class TreeEnumerator : public IEnumerator<Entry> {
    private:
        struct Frame {
            const Node* node;
            int depth;
        };

        const Node* root_;
        Frame current_{};
        DynamicArray<Frame> stack_;
        int stackSize_ = 0;

        void PushLeft(const Node* node, int depth);

    public:
        explicit TreeEnumerator(const Node* root);

        int GetDepth() const { return current_.depth; }
        bool MoveNext() override;
        const Entry& GetCurrent() const override;
        void Reset() override;
    };
};

#include "impl/AVLTree.tpp"
