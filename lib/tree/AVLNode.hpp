#pragma once

#include <cstddef>
#include <memory>

template <class Entry>
struct AVLNode {
    Entry data;
    int height = 1;
    std::unique_ptr<AVLNode> left{};
    std::unique_ptr<AVLNode> right{};
    std::size_t size = 1;
};
