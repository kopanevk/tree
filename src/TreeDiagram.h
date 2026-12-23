#pragma once

#include "tree/AVLTree.h"
#include <iosfwd>

void WriteTreeDiagram(std::ostream& output, const AVLTree<int, int>& tree);
