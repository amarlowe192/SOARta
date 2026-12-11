// CircularLinkedList.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A singly linked list whose last node points back to the first, forming a
//   ring. We keep a `tail_` pointer (tail_->next is the head) so appending is
//   O(1), and a `cursor_` that marks whose turn it is next.
//
// ROLE IN SOARta
//   Holds the agents (by index) in ROUND-ROBIN order. next() returns the
//   agent under the cursor and moves the cursor one step around the ring,
//   so ready tasks are dealt out alpha, beta, gamma, alpha, beta, ...
//   Because it is a ring there is no "end" to check for.
//
// BIG-O (n = nodes)
//   push_back ..... O(1)        next / peek ..... O(1)
//   remove ........ O(n) (must find the node and its predecessor)
//   contains ...... O(n)        forEach / clear . O(n)
//   Space: O(n)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <stdexcept>

template <typename T>
class CircularLinkedList {
public:
    CircularLinkedList() = default;
    ~CircularLinkedList() { clear(); }
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    // Appends after the tail (just "before" the head in ring order).
    void push_back(const T& value) {
        Node* node = new Node{value, nullptr};
        if (tail_ == nullptr) {
            node->next = node;  // a ring of one points to itself
            cursor_ = node;
        } else {
            node->next = tail_->next;
            tail_->next = node;
        }
        tail_ = node;
        ++size_;
    }

    // Round-robin step: returns the current element and advances the cursor.
    const T& next() {
        if (cursor_ == nullptr) throw std::underflow_error("CircularLinkedList::next on empty list");
        const T& value = cursor_->value;
        cursor_ = cursor_->next;
        return value;
    }

    const T& peek() const {
        if (cursor_ == nullptr) throw std::underflow_error("CircularLinkedList::peek on empty list");
        return cursor_->value;
    }

    // Removes the first node equal to `value`. If the cursor was on it, the
    // cursor moves to the following node so the rotation continues fairly.
    bool remove(const T& value) {
        if (tail_ == nullptr) return false;
        Node* prev = tail_;
        Node* cur = tail_->next;
        for (std::size_t i = 0; i < size_; ++i) {
            if (cur->value == value) {
                if (size_ == 1) {
                    tail_ = cursor_ = nullptr;
                } else {
                    prev->next = cur->next;
                    if (cur == tail_) tail_ = prev;
                    if (cur == cursor_) cursor_ = cur->next;
                }
                delete cur;
                --size_;
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    bool contains(const T& value) const {
        bool found = false;
        forEach([&](const T& v) { if (v == value) found = true; });
        return found;
    }

    // Visits every element once, starting at the head (insertion order).
    template <typename Fn>
    void forEach(Fn fn) const {
        if (tail_ == nullptr) return;
        const Node* n = tail_->next;
        for (std::size_t i = 0; i < size_; ++i, n = n->next) fn(n->value);
    }

    void clear() {
        if (tail_ == nullptr) return;
        Node* n = tail_->next;
        for (std::size_t i = 0; i < size_; ++i) {
            Node* following = n->next;
            delete n;
            n = following;
        }
        tail_ = cursor_ = nullptr;
        size_ = 0;
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

private:
    struct Node {
        T value;
        Node* next;
    };

    Node* tail_ = nullptr;
    Node* cursor_ = nullptr;
    std::size_t size_ = 0;
};
