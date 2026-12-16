#include <stdexcept>

constexpr TraversalOrder::TraversalOrder(TreePart first, TreePart second, TreePart third)
    : first_(first), second_(second), third_(third) {
    if (!IsValidPart(first) || !IsValidPart(second) || !IsValidPart(third))
        throw std::invalid_argument("В порядке обхода ожидались части К, Л и П");
    if (first == second || first == third || second == third)
        throw std::invalid_argument("Каждая часть К, Л и П должна встречаться один раз");
}

constexpr TreePart TraversalOrder::operator[](int index) const {
    switch (index) {
        case 0: return first_;
        case 1: return second_;
        case 2: return third_;
    }
    throw std::out_of_range("Индекс части обхода вне диапазона");
}

constexpr bool TraversalOrder::IsValidPart(TreePart part) {
    return part == TreePart::Root || part == TreePart::Left || part == TreePart::Right;
}

inline constexpr TraversalOrder TraversalOrder::KLP{TreePart::Root, TreePart::Left, TreePart::Right};
inline constexpr TraversalOrder TraversalOrder::KPL{TreePart::Root, TreePart::Right, TreePart::Left};
inline constexpr TraversalOrder TraversalOrder::LPK{TreePart::Left, TreePart::Right, TreePart::Root};
inline constexpr TraversalOrder TraversalOrder::LKP{TreePart::Left, TreePart::Root, TreePart::Right};
inline constexpr TraversalOrder TraversalOrder::PLK{TreePart::Right, TreePart::Left, TreePart::Root};
inline constexpr TraversalOrder TraversalOrder::PKL{TreePart::Right, TreePart::Root, TreePart::Left};
