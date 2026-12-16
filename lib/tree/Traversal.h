#pragma once

enum class TreePart { Root, Left, Right };

class TraversalOrder {
private:
    TreePart first_;
    TreePart second_;
    TreePart third_;

    static constexpr bool IsValidPart(TreePart part);

public:
    static constexpr int PartCount = 3;

    constexpr TraversalOrder(TreePart first, TreePart second, TreePart third);
    constexpr TreePart operator[](int index) const;

    static const TraversalOrder KLP;
    static const TraversalOrder KPL;
    static const TraversalOrder LPK;
    static const TraversalOrder LKP;
    static const TraversalOrder PLK;
    static const TraversalOrder PKL;
};

#include "impl/Traversal.tpp"
