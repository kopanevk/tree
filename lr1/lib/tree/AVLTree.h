#pragma once

#include "../containers/DynamicArray.h"
#include "../interfaces/IEnumerator.h"
#include "../KeyValue.h"
#include <concepts>
#include <cstddef>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

template <class K>
concept LessComparableKey = requires(const K& a, const K& b) {
    { a < b } -> std::convertible_to<bool>;
};

template <LessComparableKey K, class V>
class AVLTree {
public:
    using KeyValue = ::KeyValue<K, V>;

private:
    struct Node {
        KeyValue data;
        int height = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    using NodePtr = std::unique_ptr<Node>;
    NodePtr root_;
    std::size_t count_ = 0;

    bool InsertInto(NodePtr& node, KeyValue& item);
    bool RemoveFrom(NodePtr& node, const K& key);
    Node* FindNode(const K& key) const;
    static bool SameKey(const K& left, const K& right);
    bool SameShape(const Node* left, const Node* right) const;

    static int Height(const Node* node) noexcept;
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
    bool Remove(const K& key);
    V* Find(const K& key);
    const V* Find(const K& key) const;
    bool Contains(const K& key) const;

    std::size_t GetCount() const noexcept;
    int GetHeight() const noexcept;

    std::unique_ptr<IEnumerator<KeyValue>> GetEnumerator() const;

    // ЛКП. Обработчик принимает запись и, при необходимости, глубину узла.
    void ForEach(const std::function<void(const KeyValue&)>& action) const;
    void ForEach(const std::function<void(const KeyValue&, int)>& action) const;

    AVLTree Map(const std::function<KeyValue(const KeyValue&)>& function) const;
    AVLTree Where(const std::function<bool(const KeyValue&)>& predicate) const;

    // Тип A выводится из initial, затем лямбда преобразуется в std::function.
    template <class A>
    A Reduce(const std::type_identity_t<std::function<A(const KeyValue&, A)>>& function,
             A initial) const;

    AVLTree GetSubtree(const K& key) const;
    bool ContainsSubtree(const AVLTree& other) const;

    bool operator==(const AVLTree& other) const;
    bool operator!=(const AVLTree& other) const;
    AVLTree operator+(const AVLTree& other) const;

private:
    class TreeEnumerator : public IEnumerator<KeyValue> {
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
        const KeyValue& GetCurrent() const override;
        void Reset() override;
    };
};

#include "impl/AVLTree.tpp"
