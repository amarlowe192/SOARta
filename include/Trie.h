// Trie.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   A prefix tree: each edge is one character, so all strings sharing a
//   prefix share the path for that prefix. Children are kept in a small
//   DynamicArray per node (paths use few distinct characters per level).
//
// PLANNED ROLE IN SOARta
//   Prefix lookup of file paths: "which tasks touch anything under src/?"
//
// PLANNED BIG-O (m = length of the key or prefix, k = number of results)
//   insert / contains ... O(m * alphabet-per-node), effectively O(m)
//   withPrefix .......... O(m + size of the matching subtree)
//   Space O(total characters stored)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <string>

#include "DynamicArray.h"

class Trie {
public:
    Trie();
    ~Trie();
    void insert(const std::string& path, int taskId);
    bool contains(const std::string& path) const;
    DynamicArray<int> taskIdsWithPrefix(const std::string& prefix) const;
    std::size_t size() const;

private:
    struct Node {
        char ch;
        bool terminal;
        DynamicArray<int> taskIds;
        DynamicArray<Node*> children;
    };
    Node* root_ = nullptr;
    std::size_t size_ = 0;
};
