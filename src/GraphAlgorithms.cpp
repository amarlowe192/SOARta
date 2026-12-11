// GraphAlgorithms.cpp - cycle detection (Stack) and Kahn's order (Queue).
#include "GraphAlgorithms.h"

#include <cstddef>
#include <stdexcept>

#include "Queue.h"
#include "Stack.h"

namespace {

enum Color { WHITE, GRAY, BLACK };

// One DFS "call frame": which vertex, and which neighbor to try next.
struct Frame {
    int vertex = 0;
    std::size_t nextEdge = 0;
};

std::size_t idx(int v) { return static_cast<std::size_t>(v); }

}  // namespace

bool findCycle(const Graph& g, DynamicArray<int>& cycle) {
    cycle.clear();
    const std::size_t n = g.vertexCount();
    DynamicArray<int> color(n, WHITE);
    DynamicArray<int> parent(n, -1);

    for (std::size_t start = 0; start < n; ++start) {
        if (color[start] != WHITE) continue;
        Stack<Frame> stack;
        stack.push(Frame{static_cast<int>(start), 0});
        color[start] = GRAY;

        while (!stack.empty()) {
            Frame& frame = stack.top();
            const int u = frame.vertex;
            const DynamicArray<int>& out = g.neighbors(u);
            if (frame.nextEdge < out.size()) {
                const int v = out[frame.nextEdge++];  // advance before any push
                if (color[idx(v)] == WHITE) {
                    parent[idx(v)] = u;
                    color[idx(v)] = GRAY;
                    stack.push(Frame{v, 0});  // `frame` is invalid after this
                } else if (color[idx(v)] == GRAY) {
                    // Back edge u -> v: walk parents from u up to v, then reverse.
                    DynamicArray<int> reversed;
                    for (int w = u; w != v; w = parent[idx(w)]) reversed.push_back(w);
                    reversed.push_back(v);
                    for (std::size_t i = reversed.size(); i > 0; --i) cycle.push_back(reversed[i - 1]);
                    cycle.push_back(v);  // close the loop: v ... u -> v
                    return true;
                }
                // BLACK: already fully explored, nothing to do.
            } else {
                color[idx(u)] = BLACK;
                stack.pop();
            }
        }
    }
    return false;
}

DynamicArray<int> kahnOrder(const Graph& g) {
    DynamicArray<int> inDegree = g.inDegrees();
    Queue<int> ready;
    for (std::size_t v = 0; v < g.vertexCount(); ++v) {
        if (inDegree[v] == 0) ready.enqueue(static_cast<int>(v));
    }
    DynamicArray<int> order;
    while (!ready.empty()) {
        int u = ready.dequeue();
        order.push_back(u);
        for (int w : g.neighbors(u)) {
            if (--inDegree[idx(w)] == 0) ready.enqueue(w);
        }
    }
    if (order.size() != g.vertexCount()) throw std::logic_error("kahnOrder: graph has a cycle");
    return order;
}
