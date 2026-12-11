// GraphAlgorithms.h
// ---------------------------------------------------------------------------
// COMPONENT: algorithms over the dependency Graph.
//
// findCycle  - ITERATIVE depth-first search using Stack<Frame>.
//   Every vertex is WHITE (unseen), GRAY (on the current DFS path) or BLACK
//   (finished). Reaching a GRAY vertex again means we found a back edge, i.e.
//   a cycle. Following the `parent` links from the current vertex back to the
//   GRAY one recovers the exact cycle, e.g. a -> b -> c -> a.
//   Time O(V + E), extra space O(V).
//
// kahnOrder  - Kahn's topological sort using Queue<int>.
//   Start with every vertex of in-degree 0; repeatedly dequeue one, append it
//   to the order, and "remove" its outgoing edges by decrementing in-degrees;
//   any vertex that reaches 0 is enqueued. Ties are broken by vertex id
//   (file order), so the result is deterministic. Time O(V + E), space O(V).
//   If fewer than V vertices come out, the graph had a cycle.
// ---------------------------------------------------------------------------
#pragma once

#include "DynamicArray.h"
#include "Graph.h"

// Returns true and fills `cycle` (first vertex repeated at the end) if the
// graph has a cycle; returns false and leaves `cycle` empty otherwise.
bool findCycle(const Graph& g, DynamicArray<int>& cycle);

// Returns a topological order. Throws std::logic_error if the graph is cyclic.
DynamicArray<int> kahnOrder(const Graph& g);
