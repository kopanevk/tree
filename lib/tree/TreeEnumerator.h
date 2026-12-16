#pragma once

#include "../containers/DynamicArray.h"
#include "../interfaces/IEnumerator.h"
#include "Traversal.h"

template <class Entry, class Node>
class TreeEnumerator : public IEnumerator<Entry> {
private:
    struct Frame {
        const Node* node;
        int nextPart;
    };

    const Node* root_;
    const Node* current_;
    TraversalOrder order_;
    DynamicArray<Frame> stack_;
    int depth_;

public:
    TreeEnumerator(const Node* root, TraversalOrder order);

    bool MoveNext() override;
    const Entry& GetCurrent() const override;
    void Reset() override;
};

#include "impl/TreeEnumerator.tpp"
