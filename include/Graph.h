// Graph.h
// ---------------------------------------------------------------------------
// WHAT IT IS
//   A directed graph stored as ADJACENCY LISTS: vertex v owns a DynamicArray
//   of the vertices it points to. Vertices are numbered 0, 1, 2, ...
//
// ROLE IN SOARta
//   One vertex per task. An edge  dep -> task  means "dep must finish before
//   task can start". Cycle detection (Stack), Kahn's topological order
//   (Queue) and the simulator's "who becomes ready now?" step all walk it.
//
// BIG-O (V = vertices, E = edges)
//   addVertex ...... O(1) amortized       addEdge ..... O(1) amortized
//   neighbors ...... O(1) (returns a reference to the list)
//   hasEdge ........ O(out-degree)        inDegrees ... O(V + E)
//   Space: O(V + E)
//
// WHY ADJACENCY LISTS? Dependency graphs are sparse (each task has a few
//   deps), so lists use O(V + E) memory where a matrix would use O(V^2), and
//   "visit every neighbor" costs only the out-degree.
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <stdexcept>

#include "DynamicArray.h"

class Graph {
public:
    int addVertex() {
        adjacency_.push_back(DynamicArray<int>());
        return static_cast<int>(adjacency_.size()) - 1;
    }

    void addEdge(int from, int to) {
        check(from);
        check(to);
        adjacency_[static_cast<std::size_t>(from)].push_back(to);
        ++edgeCount_;
    }

    const DynamicArray<int>& neighbors(int v) const {
        check(v);
        return adjacency_[static_cast<std::size_t>(v)];
    }

    bool hasEdge(int from, int to) const {
        for (int w : neighbors(from)) {
            if (w == to) return true;
        }
        return false;
    }

    // inDegrees()[v] = number of edges pointing INTO v (unfinished deps).
    DynamicArray<int> inDegrees() const {
        DynamicArray<int> result(adjacency_.size(), 0);
        for (const DynamicArray<int>& list : adjacency_) {
            for (int w : list) ++result[static_cast<std::size_t>(w)];
        }
        return result;
    }

    std::size_t vertexCount() const { return adjacency_.size(); }
    std::size_t edgeCount() const { return edgeCount_; }

private:
    void check(int v) const {
        if (v < 0 || static_cast<std::size_t>(v) >= adjacency_.size()) {
            throw std::out_of_range("Graph: vertex id out of range");
        }
    }

    DynamicArray<DynamicArray<int>> adjacency_;
    std::size_t edgeCount_ = 0;
};
