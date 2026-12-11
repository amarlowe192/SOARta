// DynamicArray.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A growable array (a hand-written, simplified std::vector). Elements live in
//   one contiguous block of memory. When the block is full, a block twice as
//   large is allocated and the elements are moved over ("doubling").
//
// ROLE IN SOARta
//   The basic storage for almost everything else: the list of tasks and
//   agents, the adjacency lists of the Graph, the buckets of the HashTable,
//   the Stack, and the slot arrays of the circular-buffer Queue and Deque.
//
// BIG-O (n = number of elements)
//   push_back ........ O(1) amortized (O(n) on the rare call that grows)
//   pop_back ......... O(1)
//   operator[] / at .. O(1)
//   back ............. O(1)
//   reserve .......... O(n) when it grows, otherwise O(1)
//   clear ............ O(n) (resets each slot so resources are released)
//   copy ............. O(n)        move / swap ... O(1)
//   Space: O(capacity), and capacity < 2n + 4 after any sequence of pushes.
//
// WHY DOUBLING? Growing by a constant factor means n pushes cost at most
//   about 2n element moves in total, so each push is O(1) "on average"
//   (amortized). Growing by +1 each time would make n pushes cost O(n^2).
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

template <typename T>
class DynamicArray {
public:
    DynamicArray() = default;

    // Creates `count` copies of `value` (handy for "visited" arrays etc.).
    explicit DynamicArray(std::size_t count, const T& value = T())
        : data_(count ? new T[count] : nullptr), size_(count), capacity_(count) {
        for (std::size_t i = 0; i < count; ++i) data_[i] = value;
    }

    // Deep copy: the new array owns its own block.
    DynamicArray(const DynamicArray& other)
        : data_(other.capacity_ ? new T[other.capacity_] : nullptr),
          size_(other.size_), capacity_(other.capacity_) {
        for (std::size_t i = 0; i < size_; ++i) data_[i] = other.data_[i];
    }

    // Move: steal the block, leave `other` empty.
    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = other.capacity_ = 0;
    }

    // Copy-and-swap: `other` is already a copy (or a moved-from temporary).
    DynamicArray& operator=(DynamicArray other) noexcept {
        swap(other);
        return *this;
    }

    ~DynamicArray() { delete[] data_; }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    // Taking the value by copy makes arr.push_back(arr[0]) safe even when
    // the push triggers a reallocation (the argument is copied first).
    void push_back(T value) {
        if (size_ == capacity_) reallocate(capacity_ == 0 ? 4 : capacity_ * 2);
        data_[size_++] = std::move(value);
    }

    void pop_back() {
        if (size_ == 0) throw std::out_of_range("DynamicArray::pop_back on empty array");
        --size_;
        data_[size_] = T();  // release whatever the old element held
    }

    T& operator[](std::size_t i) { return data_[i]; }  // unchecked, like C arrays
    const T& operator[](std::size_t i) const { return data_[i]; }

    T& at(std::size_t i) {
        if (i >= size_) throw std::out_of_range("DynamicArray::at index out of range");
        return data_[i];
    }
    const T& at(std::size_t i) const {
        if (i >= size_) throw std::out_of_range("DynamicArray::at index out of range");
        return data_[i];
    }

    T& back() { return at(size_ - 1); }
    const T& back() const { return at(size_ - 1); }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    void reserve(std::size_t n) {
        if (n > capacity_) reallocate(n);
    }

    void clear() {
        for (std::size_t i = 0; i < size_; ++i) data_[i] = T();
        size_ = 0;
    }

    // Pointer "iterators" so range-for loops work: for (auto& x : arr) ...
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
    const T* begin() const { return data_; }
    const T* end() const { return data_ + size_; }

private:
    void reallocate(std::size_t newCapacity) {
        T* fresh = new T[newCapacity];
        for (std::size_t i = 0; i < size_; ++i) fresh[i] = std::move(data_[i]);
        delete[] data_;
        data_ = fresh;
        capacity_ = newCapacity;
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};
