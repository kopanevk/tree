#include <stdexcept>

template <class Entry, class Node>
TreeEnumerator<Entry, Node>::TreeEnumerator(const Node* root, TraversalOrder order)
    : root_(root), order_(order), stack_(root == nullptr ? 0 : root->height) {
    Reset();
}

template <class Entry, class Node>
bool TreeEnumerator<Entry, Node>::MoveNext() {
    while (depth_ > 0) {
        Frame& frame = stack_[depth_ - 1];
        if (frame.nextPart == TraversalOrder::PartCount) {
            --depth_;
            continue;
        }

        TreePart part = order_[frame.nextPart++];
        if (part == TreePart::Root) {
            current_ = frame.node;
            return true;
        }
        const Node* child = part == TreePart::Left ? frame.node->left.get() : frame.node->right.get();
        if (child != nullptr)
            stack_[depth_++] = {child, 0};
    }
    current_ = nullptr;
    return false;
}

template <class Entry, class Node>
const Entry& TreeEnumerator<Entry, Node>::GetCurrent() const {
    if (current_ == nullptr)
        throw std::out_of_range("Перечислитель вне диапазона");
    return current_->data;
}

template <class Entry, class Node>
void TreeEnumerator<Entry, Node>::Reset() {
    current_ = nullptr;
    depth_ = 0;
    if (root_ != nullptr)
        stack_[depth_++] = {root_, 0};
}
