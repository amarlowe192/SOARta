// Deque.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A double-ended queue implemented as a CIRCULAR BUFFER (same idea as
//   Queue.h), but elements can be added and removed at BOTH ends.
//   push_front moves head_ one slot backwards, wrapping from 0 to the last
//   slot: head_ = (head_ + capacity - 1) % capacity.
//
// ROLE IN SOARta
//   Each agent has a Deque that is its "line" of assigned tasks. A normal
//   task is push_back'ed (waits its turn); an URGENT task is push_front'ed,
//   so it jumps to the front of that agent's line. The agent always takes
//   its next task with pop_front.
//
// BIG-O
//   push_front / push_back ... O(1) amortized (O(n) on the call that grows)
//   pop_front / pop_back ..... O(1)
//   front / back / operator[]  O(1)       Space: O(capacity), < 2n + 4
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "DynamicArray.h"

template <typename T>
class Deque {
public:
    explicit Deque(std::size_t initialCapacity = 4)
        : slots_(initialCapacity == 0 ? 1 : initialCapacity) {}

    void push_back(T value) {
        if (count_ == slots_.size()) grow();
        slots_[physical(count_)] = std::move(value);
        ++count_;
    }

    void push_front(T value) {
        if (count_ == slots_.size()) grow();
        head_ = (head_ + slots_.size() - 1) % slots_.size();
        slots_[head_] = std::move(value);
        ++count_;
    }

    T pop_front() {
        requireNotEmpty("Deque::pop_front on empty deque");
        T value = std::move(slots_[head_]);
        slots_[head_] = T();
        head_ = (head_ + 1) % slots_.size();
        --count_;
        return value;
    }

    T pop_back() {
        requireNotEmpty("Deque::pop_back on empty deque");
        std::size_t last = physical(count_ - 1);
        T value = std::move(slots_[last]);
        slots_[last] = T();
        --count_;
        return value;
    }

    const T& front() const {
        requireNotEmpty("Deque::front on empty deque");
        return slots_[head_];
    }
    const T& back() const {
        requireNotEmpty("Deque::back on empty deque");
        return slots_[physical(count_ - 1)];
    }

    // Logical index: 0 is the front, size()-1 is the back.
    const T& operator[](std::size_t i) const {
        if (i >= count_) throw std::out_of_range("Deque index out of range");
        return slots_[physical(i)];
    }

    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    std::size_t capacity() const { return slots_.size(); }

private:
    std::size_t physical(std::size_t logical) const { return (head_ + logical) % slots_.size(); }

    void requireNotEmpty(const char* message) const {
        if (count_ == 0) throw std::underflow_error(message);
    }

    void grow() {
        DynamicArray<T> bigger(slots_.size() * 2);
        for (std::size_t i = 0; i < count_; ++i) bigger[i] = std::move(slots_[physical(i)]);
        slots_.swap(bigger);
        head_ = 0;
    }

    DynamicArray<T> slots_;
    std::size_t head_ = 0;
    std::size_t count_ = 0;
};
