// RedBlackTree.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   A self-balancing BST where each node is red or black. The coloring rules
//   (no red node has a red child; every root-to-leaf path has the same number
//   of black nodes) keep the height <= 2 log2(n + 1).
//
// PLANNED ROLE IN SOARta
//   An ordered map from task name to its final status, used to compare
//   against the AVL tree (AVL is more strictly balanced; red-black needs
//   fewer rotations on insert/remove).
//
// PLANNED BIG-O
//   insert / find / remove ... O(log n)      inOrder ... O(n)      Space O(n)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <string>

#include "DynamicArray.h"

template <typename V>
class RedBlackTree {
public:
    RedBlackTree();
    ~RedBlackTree();
    void insert(const std::string& key, const V& value);
    const V* find(const std::string& key) const;
    bool remove(const std::string& key);
    DynamicArray<std::string> inOrderKeys() const;
    std::size_t size() const;

private:
    enum class Color { Red, Black };
    struct Node {
        std::string key;
        V value;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
    };
    void rotateLeft(Node* x);
    void rotateRight(Node* y);
    void fixInsert(Node* z);
    Node* root_ = nullptr;
    std::size_t size_ = 0;
};
