// Heap.h  --  *** PLANNED FOR FINAL: declared only, not implemented ***
// ---------------------------------------------------------------------------
// WHAT IT WILL BE
//   A binary heap stored in a DynamicArray (children of slot i are 2i+1 and
//   2i+2). MaxHeap keeps the largest element on top, MinHeap the smallest.
//
// PLANNED ROLE IN SOARta
//   Replace the FIFO ready Queue with a PRIORITY ready set: the ready task
//   with the highest priority is assigned first (MaxHeap), and the next
//   finishing agent can be found with a MinHeap of finish times. Ties will be
//   broken by file order so output stays deterministic.
//
// PLANNED BIG-O
//   push / pop ... O(log n)     top ... O(1)     build from n items ... O(n)
//   Space O(n)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>

#include "DynamicArray.h"

struct LessThan {
    template <typename T>
    bool operator()(const T& a, const T& b) const { return a < b; }
};
struct GreaterThan {
    template <typename T>
    bool operator()(const T& a, const T& b) const { return b < a; }
};

// Compare(a, b) == true means `a` belongs ABOVE `b` in the heap.
template <typename T, typename Compare>
class BinaryHeap {
public:
    BinaryHeap();
    explicit BinaryHeap(const DynamicArray<T>& items);  // O(n) heapify
    void push(const T& value);
    T pop();
    const T& top() const;
    std::size_t size() const;
    bool empty() const;

private:
    void siftUp(std::size_t i);
    void siftDown(std::size_t i);
    DynamicArray<T> items_;
    Compare before_;
};

template <typename T>
using MinHeap = BinaryHeap<T, LessThan>;
template <typename T>
using MaxHeap = BinaryHeap<T, GreaterThan>;
