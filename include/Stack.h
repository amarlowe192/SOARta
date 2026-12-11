// Stack.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A LIFO stack (last in, first out) backed by a DynamicArray: the top of
//   the stack is the last element of the array.
//
// ROLE IN SOARta
//   Drives the ITERATIVE depth-first search that checks the dependency graph
//   for cycles (see GraphAlgorithms.h). Using an explicit stack instead of
//   recursion means a long dependency chain cannot overflow the call stack.
//
// BIG-O
//   push ......... O(1) amortized     pop / top ... O(1)
//   size / empty . O(1)               Space: O(n)
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

#include "DynamicArray.h"

template <typename T>
class Stack {
public:
    void push(T value) { items_.push_back(std::move(value)); }

    // Removes and returns the top element.
    T pop() {
        if (items_.empty()) throw std::underflow_error("Stack::pop on empty stack");
        T value = std::move(items_.back());
        items_.pop_back();
        return value;
    }

    // Note: the reference is invalidated by the next push (the array may grow).
    T& top() {
        if (items_.empty()) throw std::underflow_error("Stack::top on empty stack");
        return items_.back();
    }
    const T& top() const {
        if (items_.empty()) throw std::underflow_error("Stack::top on empty stack");
        return items_.back();
    }

    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }

private:
    DynamicArray<T> items_;
};
