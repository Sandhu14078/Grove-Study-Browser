#pragma once
#include "BST.h"

// Same ordered-node interface as BST, with AVL rebalancing enabled.
template<class T, class Compare>
using AVLTree = BST<T, Compare, true>;
