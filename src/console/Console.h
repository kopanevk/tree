#pragma once

#include "tree/AVLTree.h"
#include <iosfwd>

void RunConsole(std::istream& input, std::ostream& output);
void WriteTreeDiagram(std::ostream& output, const AVLTree<int, int>& tree);
