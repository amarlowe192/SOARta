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
// Exit codes: 0 = success, 1 = bad input, 2 = dependency cycle.
// ---------------------------------------------------------------------------
#pragma once

#include <istream>
#include <ostream>
#include <string>

// Runs the whole workflow on one scenario. `label` is only used in messages.
// Normal output goes to `out`; error messages go to `err`.
int runSoarta(std::istream& in, const std::string& label, std::ostream& out, std::ostream& err);
