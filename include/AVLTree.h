// AVLTree.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   A self-balancing binary search tree: after each insert, rotations keep
//   the heights of every node's two subtrees within 1 of each other, so the
//   height is always O(log n).
//
// PLANNED ROLE IN SOARta
//   Session history keyed by simulated time: time -> event description, with
//   range queries such as "what happened between t=3 and t=8?".
//
// PLANNED BIG-O
//   insert / find ....... O(log n)  (at most one or two rotations per insert)
//   range(lo, hi) ....... O(log n + k) for k results       Space O(n)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <string>

#include "DynamicArray.h"

class AVLTree {
public:
    AVLTree();
    ~AVLTree();
    void insert(int time, const std::string& event);
    const std::string* find(int time) const;
    DynamicArray<std::string> range(int fromTime, int toTime) const;
    std::size_t size() const;
    int height() const;

private:
    struct Node {
        int time;
        std::string event;
        int height;
        Node* left;
        Node* right;
    };
    static Node* rotateLeft(Node* x);
    static Node* rotateRight(Node* y);
    static Node* rebalance(Node* n);
    Node* root_ = nullptr;
    std::size_t size_ = 0;
};
