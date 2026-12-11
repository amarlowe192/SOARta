// Queue.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A FIFO queue (first in, first out) implemented as a CIRCULAR BUFFER: a
//   fixed number of slots (a DynamicArray) plus a `head_` index and a
//   `count_`. The back of the queue is at (head_ + count_) % capacity, so
//   indices "wrap around" the end of the array instead of shifting elements.
//   When every slot is used, the buffer doubles and the elements are copied
//   out in queue order (which "unwraps" them to start at slot 0).
//
// ROLE IN SOARta
//   (1) Kahn's algorithm: holds the vertices whose in-degree reached 0.
//   (2) The simulator's READY list: tasks whose dependencies are all done,
//       waiting to be handed to an agent in round-robin order.
//
// BIG-O
//   enqueue ........ O(1) amortized (O(n) on the call that grows)
//   dequeue / front  O(1)            size / empty ... O(1)
//   Space: O(capacity), capacity < 2n + 4
//
// WHY A CIRCULAR BUFFER? Removing from the front of a plain array costs O(n)
//   (everything shifts left). Moving `head_` forward instead costs O(1).
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "DynamicArray.h"

template <typename T>
class Queue {
public:
    explicit Queue(std::size_t initialCapacity = 4)
        : slots_(initialCapacity == 0 ? 1 : initialCapacity) {}

    void enqueue(T value) {
        if (count_ == slots_.size()) grow();
        slots_[(head_ + count_) % slots_.size()] = std::move(value);
        ++count_;
    }

    T dequeue() {
        if (count_ == 0) throw std::underflow_error("Queue::dequeue on empty queue");
        T value = std::move(slots_[head_]);
        slots_[head_] = T();
        head_ = (head_ + 1) % slots_.size();
        --count_;
        return value;
    }

    const T& front() const {
        if (count_ == 0) throw std::underflow_error("Queue::front on empty queue");
        return slots_[head_];
    }

    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    std::size_t capacity() const { return slots_.size(); }

private:
    void grow() {
        DynamicArray<T> bigger(slots_.size() * 2);
        for (std::size_t i = 0; i < count_; ++i) {
            bigger[i] = std::move(slots_[(head_ + i) % slots_.size()]);
        }
        slots_.swap(bigger);
        head_ = 0;
    }

    DynamicArray<T> slots_;
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};
