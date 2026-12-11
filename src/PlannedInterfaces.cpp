// PlannedInterfaces.cpp
// The headers below are PLANNED FOR FINAL: they declare interfaces only.
// Including them here makes the compiler check every declaration on each
// build, even though nothing calls them yet.
#include "AVLTree.h"
#include "BinarySearchTree.h"
#include "Heap.h"
#include "LRUCache.h"
#include "RedBlackTree.h"
#include "Sorting.h"
#include "Trie.h"

// Instantiating the class templates checks that their member declarations
// are well-formed (no member function is defined or called).
static_assert(sizeof(MinHeap<int>) > 0, "MinHeap interface must compile");
static_assert(sizeof(MaxHeap<int>) > 0, "MaxHeap interface must compile");
static_assert(sizeof(LRUCache<int>) > 0, "LRUCache interface must compile");
static_assert(sizeof(RedBlackTree<int>) > 0, "RedBlackTree interface must compile");
static_assert(sizeof(BinarySearchTree) > 0 && sizeof(AVLTree) > 0 && sizeof(Trie) > 0,
              "tree interfaces must compile");
