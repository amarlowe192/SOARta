// Dispatcher.h
// ---------------------------------------------------------------------------
// COMPONENT: the end-to-end workflow.
//
//   parse scenario  ->  registries (HashTable)  ->  dependency Graph
//     ->  cycle check (Stack DFS)  ->  valid order (Kahn, Queue)
//     ->  dispatch + simulate (ready Queue, round-robin CircularLinkedList,
//         one Deque "line" per agent)  ->  timeline + summary
//
// SIMULATION RULES (all deterministic, so the same input gives the same
// output every time):
//   At each time step t, in this order:
//   1. DONE:   every agent whose task ends at t finishes it (agents in file
//              order). Dependents whose last dependency just finished join
//              the READY queue (in the order their edges were declared).
//   2. ASSIGN: each READY task (FIFO) goes to the next agent in round-robin
//              order. Normal tasks join the BACK of that agent's line;
//              urgent tasks jump to the FRONT.
//   3. START:  every idle agent with a non-empty line starts its front task.
//   Then time jumps to the earliest finish time among busy agents.
//
// TWO WAYS TO USE IT
//   runWorkflow() does all of the work above and returns a WorkflowResult:
//   every event, a snapshot of the data structures after every event, and
//   the summary. It prints nothing.
//   runSoarta() calls runWorkflow() and prints the result as text (this is
//   what the command-line program shows). The GUI (gui/) reads the same
//   WorkflowResult, so the scheduling code exists in one place only.
//
// Exit codes: 0 = success, 1 = bad input, 2 = dependency cycle.
// ---------------------------------------------------------------------------
#pragma once

#include <cstddef>
#include <istream>
#include <ostream>
#include <string>

#include "DynamicArray.h"
#include "Scenario.h"

enum class EventKind { Done, Assign, Start };

// One line of the timeline. Task and agent are indexes into the scenario.
struct Event {
    int time = 0;
    EventKind kind = EventKind::Done;
    int task = -1;
    int agent = -1;
    bool front = false;           // ASSIGN: urgent, so push_front instead of push_back
    int endsAt = 0;               // START: when the task will finish
    DynamicArray<int> lineAfter;  // ASSIGN: the agent's Deque after the push
    DynamicArray<int> released;   // DONE: dependents that joined the ready Queue
};

// What one agent looks like at a moment of the simulation.
struct AgentView {
    DynamicArray<int> line;  // its Deque, front first
    int current = -1;        // running task, -1 = idle
    int finishAt = 0;        // when `current` ends
    int busyTime = 0;        // total duration of the tasks it has started
    int completed = 0;       // tasks it has finished
};

// The state of every data structure right after an event (or, for
// snapshot 0, before the first event).
struct Snapshot {
    int time = 0;
    std::size_t eventCount = 0;      // events[0 .. eventCount) have happened
    DynamicArray<int> ready;         // the ready Queue, front first
    DynamicArray<AgentView> agents;  // in file order
    int nextAgent = 0;               // the CircularLinkedList cursor: whose turn is next
    DynamicArray<int> finished;      // completion order so far
};

struct Edge {
    int from = 0;  // must finish first
    int to = 0;
};

// Facts about a HashTable registry, for display.
struct HashTableInfo {
    std::size_t entries = 0;
    std::size_t buckets = 0;
    std::size_t longestChain = 0;
    DynamicArray<int> bucketOf;  // bucketOf[i] = bucket that item i's name hashes to
};

struct WorkflowResult {
    int code = 0;           // 0 = success, 1 = bad input, 2 = dependency cycle
    std::string error;      // the message for codes 1 and 2 (without "error: ")
    Scenario scenario;      // filled unless the file could not be parsed
    std::size_t nameWidth = 5;  // longest agent or task name, at least 5

    // Filled once the registries and the graph are built (code 0 or 2).
    HashTableInfo taskTable;
    HashTableInfo agentTable;
    DynamicArray<Edge> edges;   // in declaration order
    DynamicArray<int> layer;    // layer[i] = drawing column of task i (longest path from a start task)
    DynamicArray<int> cycle;    // code 2: the cycle, first task repeated at the end

    // Filled only on success (code 0).
    DynamicArray<int> order;            // Kahn's topological order
    DynamicArray<Event> events;         // the whole timeline
    DynamicArray<Snapshot> snapshots;   // snapshots.size() == events.size() + 1
    int makespan = 0;
    DynamicArray<int> completionOrder;
    DynamicArray<AgentView> finalAgents;  // busy time and task counts at the end
};

// Runs the whole workflow on one scenario. `label` is only used in messages.
WorkflowResult runWorkflow(std::istream& in, const std::string& label);

// Runs the workflow and prints it. Normal output goes to `out`; error
// messages go to `err`. Returns the exit code.
int runSoarta(std::istream& in, const std::string& label, std::ostream& out, std::ostream& err);

// "ASSIGN hotfix -> alpha FRONT (urgent)" style text for one event, without
// the time and without column padding. Used by the GUI's event log.
std::string describeEvent(const WorkflowResult& r, const Event& e);
