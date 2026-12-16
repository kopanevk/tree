#pragma once

#include <iosfwd>

template <class K, class V>
class AVLTree;

void RunConsole(std::istream& input, std::ostream& output);
void WriteTreeDiagram(std::ostream& output, const AVLTree<int, int>& tree);
