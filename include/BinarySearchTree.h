// BinarySearchTree.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   An (unbalanced) binary search tree: for every node, keys in the left
//   subtree are smaller and keys in the right subtree are larger.
//
// PLANNED ROLE IN SOARta
//   "Context index" keyed by file path: path -> list of task ids that touch
//   that file, listed in sorted path order by an in-order traversal.
//
// PLANNED BIG-O (h = height; h = O(log n) on random input, O(n) worst case)
//   insert / find / remove ... O(h)      inOrder ... O(n)      Space O(n)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <string>

#include "DynamicArray.h"

class BinarySearchTree {
public:
    BinarySearchTree();
    ~BinarySearchTree();
    void insert(const std::string& path, int taskId);   // adds taskId to the path's list
    const DynamicArray<int>* find(const std::string& path) const;
    bool remove(const std::string& path);
    DynamicArray<std::string> inOrderPaths() const;
    std::size_t size() const;
    int height() const;

private:
    struct Node {
        std::string path;
        DynamicArray<int> taskIds;
        Node* left;
        Node* right;
    };
    Node* root_ = nullptr;
    std::size_t size_ = 0;
};
