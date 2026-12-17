#pragma once

#include "../containers/DynamicArray.h"
#include "../interfaces/ICollection.h"
#include "../interfaces/IEnumerable.h"
#include "../interfaces/IEnumerator.h"
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>

template <class K, class V>
struct KeyValue {
    K key;
    V value;
};

template <class K, class V>
class AVLTree : public ICollection<KeyValue<K, V>, K>,
                public IEnumerable<KeyValue<K, V>> {
public:
    using Entry = KeyValue<K, V>;

private:
    struct Node {
        Entry data;
        int height = 1;
        std::unique_ptr<Node> left{};
        std::unique_ptr<Node> right{};
        std::size_t size = 1;
    };

    using NodePtr = std::unique_ptr<Node>;
    NodePtr root_;

    bool InsertInto(NodePtr& node, Entry& item);
    bool RemoveFrom(NodePtr& node, const K& key);
    const Node* FindNode(const K& key) const;
    static bool SameKey(const K& left, const K& right);
    bool SameShape(const Node* left, const Node* right) const;

    static int Height(const Node* node) noexcept;
    static int HeightFromChildren(int leftHeight, int rightHeight) noexcept;
    static std::size_t Size(const Node* node) noexcept;
    static int Balance(const Node& node) noexcept;
    static void Update(Node& node) noexcept;
    static void RotateLeft(NodePtr& node) noexcept;
    static void RotateRight(NodePtr& node) noexcept;
    static void Rebalance(NodePtr& node) noexcept;
    static NodePtr DetachMin(NodePtr& node) noexcept;
    static NodePtr Clone(const Node* node);

    bool IsValid(const Node* node, const K* lower, const K* upper) const;
    bool IsWithin(const K& key, const K* lower, const K* upper) const;

public:
    AVLTree() = default;
    AVLTree(const AVLTree& other);
    AVLTree(AVLTree&& other) = default;
    AVLTree& operator=(const AVLTree& other);
    AVLTree& operator=(AVLTree&& other) = default;

    bool Insert(K key, V value);
    bool Insert(Entry entry);
    bool Remove(const K& key);
    const V* Find(const K& key) const;
    bool Contains(const K& key) const override;

    const Entry& Get(std::size_t index) const override;
    std::size_t GetCount() const noexcept override;
    int GetHeight() const noexcept;
    bool CheckInvariants() const;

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

    // Импорт дерева по парам «узел — родитель».
    struct ParentPair {
        Entry entry{};
        std::optional<K> parentKey;
    };

    static AVLTree FromPairs(const DynamicArray<ParentPair>& pairs);

private:
    struct ImportLinks {
        int left;
        int right;
        int height;
    };

    static constexpr int NoNode = -1;
    int LinkPairs(const DynamicArray<ParentPair>& pairs, DynamicArray<ImportLinks>& links) const;
    void CheckLinks(const DynamicArray<ParentPair>& pairs, DynamicArray<ImportLinks>& links,
                   int root) const;
    static NodePtr BuildFromLinks(const DynamicArray<ParentPair>& pairs,
                                 const DynamicArray<ImportLinks>& links, int index);

    class TreeEnumerator : public IEnumerator<Entry> {
    private:
        struct Frame {
            const Node* node;
            int depth;
        };

        const Node* root_;
        Frame current_{};
        DynamicArray<Frame> stack_;
        int count_ = 0;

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
