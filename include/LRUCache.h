// LRUCache.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   DoublyLinkedList<T>: nodes with prev/next pointers, so a node can be
//   unlinked or moved to the front in O(1) when we already hold a pointer.
//   LRUCache<V>: a "least recently used" cache = DoublyLinkedList (most
//   recent at the front) + HashTable<Node*> (key -> list node).
//
// PLANNED ROLE IN SOARta
//   Cache recently used per-file context for agents; when full, evict the
//   least recently used entry (the list's back).
//
// PLANNED BIG-O
//   DoublyLinkedList: push_front / pop_back / unlink / moveToFront  O(1)
//   LRUCache: get / put  O(1) average,  Space O(capacity)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <string>

#include "HashTable.h"

template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T value;
        Node* prev;
        Node* next;
    };
    DoublyLinkedList();
    ~DoublyLinkedList();
    Node* push_front(const T& value);
    void moveToFront(Node* node);
    void unlink(Node* node);   // detaches and deletes `node`
    T pop_back();
    std::size_t size() const;
    bool empty() const;

private:
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    std::size_t size_ = 0;
};

template <typename V>
class LRUCache {
public:
    explicit LRUCache(std::size_t capacity);
    bool get(const std::string& key, V& valueOut);  // marks key as most recent
    void put(const std::string& key, const V& value);  // may evict the LRU entry
    std::size_t size() const;
    std::size_t capacity() const;

private:
    struct Entry {
        std::string key;
        V value;
    };
    DoublyLinkedList<Entry> order_;
    HashTable<typename DoublyLinkedList<Entry>::Node*> index_;
    std::size_t capacity_;
};
