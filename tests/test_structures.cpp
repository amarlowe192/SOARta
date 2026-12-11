// test_structures.cpp - unit tests for every implemented data structure,
// the graph algorithms and the scenario parser.
#include <sstream>
#include <stdexcept>
#include <string>

#include "CircularLinkedList.h"
#include "Deque.h"
#include "DynamicArray.h"
#include "Graph.h"
#include "GraphAlgorithms.h"
#include "HashTable.h"
#include "Queue.h"
#include "Scenario.h"
#include "Stack.h"
#include "TestRunner.h"

namespace {

std::string join(const DynamicArray<int>& a) {
    std::string s;
    for (std::size_t i = 0; i < a.size(); ++i) s += (i ? "," : "") + std::to_string(a[i]);
    return s;
}

template <typename D>
std::string joinDeque(const D& d) {
    std::string s;
    for (std::size_t i = 0; i < d.size(); ++i) s += (i ? "," : "") + std::to_string(d[i]);
    return s;
}

Graph makeGraph(int vertices, std::initializer_list<std::pair<int, int>> edges) {
    Graph g;
    for (int i = 0; i < vertices; ++i) g.addVertex();
    for (const auto& e : edges) g.addEdge(e.first, e.second);
    return g;
}

}  // namespace

// ----- DynamicArray --------------------------------------------------------
TEST(dynamic_array_starts_empty) {
    DynamicArray<int> a;
    CHECK(a.empty());
    CHECK_EQ(a.size(), 0u);
    CHECK_EQ(a.capacity(), 0u);
    CHECK_THROWS(a.at(0), std::out_of_range);
    CHECK_THROWS(a.back(), std::out_of_range);
    CHECK_THROWS(a.pop_back(), std::out_of_range);
}

TEST(dynamic_array_single_element) {
    DynamicArray<int> a;
    a.push_back(7);
    CHECK_EQ(a.size(), 1u);
    CHECK_EQ(a[0], 7);
    CHECK_EQ(a.back(), 7);
    a.pop_back();
    CHECK(a.empty());
}

TEST(dynamic_array_grows_by_doubling) {
    DynamicArray<int> a;
    for (int i = 0; i < 100; ++i) a.push_back(i);
    CHECK_EQ(a.size(), 100u);
    CHECK_EQ(a.capacity(), 128u);  // 4 -> 8 -> 16 -> 32 -> 64 -> 128
    bool allKept = true;
    for (int i = 0; i < 100; ++i) allKept = allKept && a[static_cast<std::size_t>(i)] == i;
    CHECK(allKept);
}

TEST(dynamic_array_push_own_element_during_resize) {
    DynamicArray<int> a;
    for (int i = 1; i <= 4; ++i) a.push_back(i);  // exactly full
    a.push_back(a[0]);                              // argument lives inside the array
    CHECK_EQ(a[4], 1);
    CHECK_EQ(a.capacity(), 8u);
}

TEST(dynamic_array_copy_is_deep_and_move_empties) {
    DynamicArray<std::string> a;
    a.push_back("x");
    DynamicArray<std::string> copy = a;
    copy[0] = "changed";
    CHECK_EQ(a[0], std::string("x"));
    DynamicArray<std::string> moved = std::move(a);
    CHECK_EQ(moved[0], std::string("x"));
    CHECK(a.empty());  // NOLINT: moved-from state is defined as empty
}

TEST(dynamic_array_count_constructor_and_clear) {
    DynamicArray<std::string> s(3, "x");
    CHECK_EQ(s.size(), 3u);
    CHECK_EQ(s[2], std::string("x"));
    s.clear();
    CHECK(s.empty());
    CHECK_EQ(s.capacity(), 3u);
}

// ----- HashTable -----------------------------------------------------------
TEST(hash_table_empty) {
    HashTable<int> h;
    CHECK(h.empty());
    CHECK(h.find("missing") == nullptr);
    CHECK(!h.contains("missing"));
    CHECK(!h.remove("missing"));
}

TEST(hash_table_insert_find_and_duplicate_keys) {
    HashTable<int> h;
    CHECK(h.insert("fetch", 0));
    CHECK(h.insert("parse", 1));
    CHECK(!h.insert("fetch", 99));  // duplicate rejected
    CHECK_EQ(*h.find("fetch"), 0);  // original value kept
    CHECK_EQ(*h.find("parse"), 1);
    CHECK_EQ(h.size(), 2u);
}

TEST(hash_table_collisions_share_one_chain) {
    HashTable<int> h(1, 100.0);  // one bucket, never resizes: everything collides
    for (int i = 0; i < 5; ++i) h.insert("k" + std::to_string(i), i);
    CHECK_EQ(h.bucketCount(), 1u);
    CHECK_EQ(h.longestChain(), 5u);
    CHECK_EQ(*h.find("k3"), 3);
    CHECK(h.remove("k4"));  // head of the chain (inserted last)
    CHECK(h.remove("k2"));  // middle
    CHECK(h.remove("k0"));  // tail
    CHECK(!h.remove("k0"));
    CHECK_EQ(h.size(), 2u);
    CHECK_EQ(h.longestChain(), 2u);
    CHECK(h.find("k0") == nullptr && h.find("k2") == nullptr && h.find("k4") == nullptr);
    CHECK(h.contains("k1") && h.contains("k3"));
}

TEST(hash_table_resizes_on_load_factor) {
    HashTable<int> h(4);
    for (int i = 0; i < 3; ++i) h.insert("t" + std::to_string(i), i);
    CHECK_EQ(h.bucketCount(), 4u);  // 3/4 = 0.75 is still allowed
    h.insert("t3", 3);
    CHECK_EQ(h.bucketCount(), 8u);  // 4/4 would exceed 0.75 -> doubled first
    for (int i = 4; i < 1000; ++i) h.insert("t" + std::to_string(i), i);
    CHECK(h.loadFactor() <= 0.75);
    bool allFound = true;
    for (int i = 0; i < 1000; ++i) {
        const int* v = h.find("t" + std::to_string(i));
        allFound = allFound && v != nullptr && *v == i;
    }
    CHECK(allFound);
    CHECK_EQ(h.size(), 1000u);
}

TEST(hash_table_remove_then_reinsert) {
    HashTable<int> h;
    h.insert("a", 1);
    CHECK(h.remove("a"));
    CHECK(h.empty());
    CHECK(h.insert("a", 2));
    CHECK_EQ(*h.find("a"), 2);
}

TEST(hash_function_is_fnv1a) {
    CHECK_EQ(HashTable<int>::hash(""), 14695981039346656037ULL);  // offset basis
    CHECK_EQ(HashTable<int>::hash("a"), 0xaf63dc4c8601ec8cULL);     // published test vector
}

// ----- Graph ---------------------------------------------------------------
TEST(graph_adjacency_lists) {
    Graph g;
    CHECK_EQ(g.vertexCount(), 0u);
    CHECK_THROWS(g.neighbors(0), std::out_of_range);
    CHECK_EQ(g.addVertex(), 0);
    CHECK_EQ(g.addVertex(), 1);
    CHECK_EQ(g.addVertex(), 2);
    g.addEdge(0, 1);
    g.addEdge(0, 2);
    g.addEdge(1, 2);
    CHECK_EQ(join(g.neighbors(0)), std::string("1,2"));  // insertion order kept
    CHECK_EQ(join(g.inDegrees()), std::string("0,1,2"));
    CHECK(g.hasEdge(0, 2));
    CHECK(!g.hasEdge(2, 0));
    CHECK_EQ(g.edgeCount(), 3u);
    CHECK_THROWS(g.addEdge(0, 5), std::out_of_range);
    CHECK_THROWS(g.addEdge(-1, 0), std::out_of_range);
}

// ----- Stack ---------------------------------------------------------------
TEST(stack_lifo_and_empty_errors) {
    Stack<int> s;
    CHECK(s.empty());
    CHECK_THROWS(s.pop(), std::underflow_error);
    CHECK_THROWS(s.top(), std::underflow_error);
    for (int i = 1; i <= 50; ++i) s.push(i);  // forces several resizes
    CHECK_EQ(s.size(), 50u);
    CHECK_EQ(s.top(), 50);
    s.top() = 500;
    CHECK_EQ(s.pop(), 500);
    bool lifo = true;
    for (int i = 49; i >= 1; --i) lifo = lifo && s.pop() == i;
    CHECK(lifo);
    CHECK(s.empty());
}

// ----- Queue ---------------------------------------------------------------
TEST(queue_fifo_single_and_empty_errors) {
    Queue<int> q;
    CHECK_THROWS(q.dequeue(), std::underflow_error);
    CHECK_THROWS(q.front(), std::underflow_error);
    q.enqueue(42);
    CHECK_EQ(q.front(), 42);
    CHECK_EQ(q.dequeue(), 42);
    CHECK(q.empty());
}

TEST(queue_wraparound_without_growing) {
    Queue<int> q(4);
    q.enqueue(1); q.enqueue(2); q.enqueue(3);
    CHECK_EQ(q.dequeue(), 1);
    CHECK_EQ(q.dequeue(), 2);
    q.enqueue(4); q.enqueue(5); q.enqueue(6);  // 5 and 6 wrap to slots 0 and 1
    CHECK_EQ(q.capacity(), 4u);
    CHECK_EQ(q.size(), 4u);
    std::string order;
    while (!q.empty()) order += std::to_string(q.dequeue());
    CHECK_EQ(order, std::string("3456"));
}

TEST(queue_grows_while_wrapped_keeps_order) {
    Queue<int> q(4);
    q.enqueue(1); q.enqueue(2); q.enqueue(3);
    q.dequeue(); q.dequeue();
    q.enqueue(4); q.enqueue(5); q.enqueue(6);  // full and wrapped
    q.enqueue(7);                              // grows to 8 and unwraps
    CHECK_EQ(q.capacity(), 8u);
    std::string order;
    while (!q.empty()) order += std::to_string(q.dequeue());
    CHECK_EQ(order, std::string("34567"));
}

// ----- Deque ---------------------------------------------------------------
TEST(deque_both_ends_and_empty_errors) {
    Deque<int> d;
    CHECK_THROWS(d.pop_front(), std::underflow_error);
    CHECK_THROWS(d.pop_back(), std::underflow_error);
    d.push_back(2);
    d.push_front(1);
    d.push_back(3);
    CHECK_EQ(joinDeque(d), std::string("1,2,3"));
    CHECK_EQ(d.front(), 1);
    CHECK_EQ(d.back(), 3);
    CHECK_EQ(d.pop_back(), 3);
    CHECK_EQ(d.pop_front(), 1);
    CHECK_EQ(d.front(), d.back());  // single element
    CHECK_EQ(d.pop_front(), 2);
    CHECK(d.empty());
}

TEST(deque_push_front_wraps_to_last_slot) {
    Deque<int> d(4);
    d.push_front(1);  // head moves from slot 0 to slot 3
    d.push_front(2);  // slot 2
    d.push_back(3);   // slot 0
    CHECK_EQ(d.capacity(), 4u);
    CHECK_EQ(joinDeque(d), std::string("2,1,3"));
}

TEST(deque_grows_while_wrapped) {
    Deque<int> d(4);
    d.push_front(1); d.push_front(2); d.push_back(3); d.push_back(4);  // full, wrapped
    d.push_front(5);  // grows
    CHECK_EQ(d.capacity(), 8u);
    CHECK_EQ(joinDeque(d), std::string("5,2,1,3,4"));
    CHECK_THROWS(d[5], std::out_of_range);
}

TEST(deque_urgent_task_jumps_the_line) {
    Deque<int> line;  // models one agent's line of task ids
    line.push_back(10);
    line.push_back(11);
    line.push_front(99);  // urgent
    CHECK_EQ(line.pop_front(), 99);
    CHECK_EQ(line.pop_front(), 10);
}

// ----- CircularLinkedList --------------------------------------------------
TEST(circular_list_empty) {
    CircularLinkedList<int> c;
    CHECK(c.empty());
    CHECK_THROWS(c.next(), std::underflow_error);
    CHECK_THROWS(c.peek(), std::underflow_error);
    CHECK(!c.remove(1));
}

TEST(circular_list_single_node_repeats) {
    CircularLinkedList<int> c;
    c.push_back(7);
    CHECK_EQ(c.next(), 7);
    CHECK_EQ(c.next(), 7);  // a ring of one points to itself
}

TEST(circular_list_round_robin_wraps) {
    CircularLinkedList<int> c;
    c.push_back(1); c.push_back(2); c.push_back(3);
    std::string order;
    for (int i = 0; i < 7; ++i) order += std::to_string(c.next());
    CHECK_EQ(order, std::string("1231231"));
}

TEST(circular_list_remove_cursor_tail_and_last) {
    CircularLinkedList<int> c;
    c.push_back(1); c.push_back(2); c.push_back(3);
    CHECK_EQ(c.next(), 1);  // cursor now on 2
    CHECK(c.remove(2));     // removing the cursor node moves it to 3
    CHECK_EQ(c.peek(), 3);
    CHECK(c.remove(3));     // the tail
    CHECK_EQ(c.size(), 1u);
    CHECK_EQ(c.next(), 1);
    CHECK_EQ(c.next(), 1);
    CHECK(c.remove(1));     // the only node
    CHECK(c.empty());
    CHECK_THROWS(c.next(), std::underflow_error);
    c.push_back(4);         // still usable afterwards
    CHECK_EQ(c.next(), 4);
}

TEST(circular_list_foreach_and_contains) {
    CircularLinkedList<std::string> c;
    c.push_back("alpha"); c.push_back("beta");
    c.next();  // the cursor does not change forEach's starting point
    std::string all;
    c.forEach([&](const std::string& s) { all += s + ";"; });
    CHECK_EQ(all, std::string("alpha;beta;"));
    CHECK(c.contains("beta"));
    CHECK(!c.contains("gamma"));
}

// ----- Graph algorithms ----------------------------------------------------
TEST(find_cycle_none_on_dag) {
    Graph g = makeGraph(4, {{0, 1}, {0, 2}, {1, 3}, {2, 3}});
    DynamicArray<int> cycle;
    CHECK(!findCycle(g, cycle));
    CHECK(cycle.empty());
    Graph empty;
    CHECK(!findCycle(empty, cycle));
}

TEST(find_cycle_self_loop) {
    Graph g = makeGraph(1, {{0, 0}});
    DynamicArray<int> cycle;
    CHECK(findCycle(g, cycle));
    CHECK_EQ(join(cycle), std::string("0,0"));
}

TEST(find_cycle_reports_actual_cycle) {
    Graph g = makeGraph(5, {{0, 1}, {1, 2}, {2, 3}, {3, 1}, {3, 4}});
    DynamicArray<int> cycle;
    CHECK(findCycle(g, cycle));
    CHECK_EQ(join(cycle), std::string("1,2,3,1"));  // vertex 0 leads in but is not on it
}

TEST(find_cycle_in_later_component) {
    Graph g = makeGraph(4, {{0, 1}, {2, 3}, {3, 2}});
    DynamicArray<int> cycle;
    CHECK(findCycle(g, cycle));
    CHECK_EQ(join(cycle), std::string("2,3,2"));
}

TEST(kahn_order_is_valid_and_deterministic) {
    Graph g = makeGraph(5, {{0, 1}, {0, 2}, {1, 3}, {2, 3}});  // vertex 4 is isolated
    CHECK_EQ(join(kahnOrder(g)), std::string("0,4,1,2,3"));
    Graph cyclic = makeGraph(2, {{0, 1}, {1, 0}});
    CHECK_THROWS(kahnOrder(cyclic), std::logic_error);
    CHECK(kahnOrder(Graph()).empty());
}

TEST(iterative_dfs_handles_long_chain) {
    Graph g;  // 100000-long chain: recursion this deep could overflow the call stack
    const int n = 100000;
    for (int i = 0; i < n; ++i) g.addVertex();
    for (int i = 0; i + 1 < n; ++i) g.addEdge(i, i + 1);
    DynamicArray<int> cycle;
    CHECK(!findCycle(g, cycle));
    g.addEdge(n - 1, 0);
    CHECK(findCycle(g, cycle));
    CHECK_EQ(cycle.size(), static_cast<std::size_t>(n) + 1);
}

// ----- Scenario parser -----------------------------------------------------
namespace {
std::string parseError(const std::string& text) {
    std::istringstream in(text);
    try {
        parseScenario(in);
    } catch (const ScenarioError& e) {
        return e.what();
    }
    return "(no error)";
}
}  // namespace

TEST(parse_scenario_fields) {
    std::istringstream in(
        "# comment line\n"
        "agent a1\n"
        "\n"
        "task t1 2 3\n"
        "task t2 0 1 deps=t1,t0 urgent file=src/x.cpp   # trailing comment\n");
    Scenario s = parseScenario(in);
    CHECK_EQ(s.agents.size(), 1u);
    CHECK_EQ(s.agents[0], std::string("a1"));
    CHECK_EQ(s.tasks.size(), 2u);
    CHECK_EQ(s.tasks[0].priority, 2);
    CHECK_EQ(s.tasks[0].duration, 3);
    CHECK(!s.tasks[0].urgent);
    const Task& t = s.tasks[1];
    CHECK_EQ(t.deps.size(), 2u);
    CHECK_EQ(t.deps[1], std::string("t0"));
    CHECK(t.urgent);
    CHECK_EQ(t.file, std::string("src/x.cpp"));
}

TEST(parse_scenario_errors_name_the_line) {
    CHECK_EQ(parseError("agent\n"), std::string("line 1: expected: agent <name>"));
    CHECK_EQ(parseError("agent a\ntask t x 1\n"), std::string("line 2: priority 'x' is not an integer"));
    CHECK_EQ(parseError("task t 1 2x\n"), std::string("line 1: duration '2x' is not an integer"));
    CHECK_EQ(parseError("task t 1 0\n"), std::string("line 1: duration must be >= 1"));
    CHECK_EQ(parseError("task t 1 99999999999\n"), std::string("line 1: duration '99999999999' is not an integer"));
    CHECK_EQ(parseError("task t 1 2 fast\n"), std::string("line 1: unknown option 'fast'"));
    CHECK_EQ(parseError("task t 1 2 deps=\n"), std::string("line 1: deps= needs at least one task name"));
    CHECK_EQ(parseError("task t 1 2 deps=a,,b\n"), std::string("line 1: invalid dependency name ''"));
    CHECK_EQ(parseError("job t\n"), std::string("line 1: unknown keyword 'job' (expected 'agent' or 'task')"));
}
