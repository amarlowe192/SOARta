// Scenario.h
// ---------------------------------------------------------------------------
// COMPONENT: scenario file parser.
//
// FILE FORMAT (one item per line; '#' starts a comment; blank lines ignored)
//   agent <name>
//   task  <name> <priority> <duration> [deps=a,b,...] [urgent] [file=<path>]
//
//   priority : integer >= 0 (shown in reports; used for ordering in the
//              final version's heap-based ready set, not at the checkpoint)
//   duration : integer >= 1, in simulated time units
//   deps     : tasks that must finish before this one can start
//   urgent   : the task jumps to the FRONT of its agent's line
//   file     : a path the task touches (informational at the checkpoint)
//
// Parsing only checks the shape of each line. Name-level checks (duplicates,
// unknown dependencies, cycles) happen in Dispatcher.cpp with the HashTable
// and Graph. Errors are thrown as ScenarioError("line N: ...").
// ---------------------------------------------------------------------------
#pragma once

#include <istream>
#include <stdexcept>
#include <string>

#include "DynamicArray.h"

struct Task {
    std::string name;
    int priority = 0;
    int duration = 0;
    DynamicArray<std::string> deps;
    bool urgent = false;
    std::string file;
};

struct Scenario {
    DynamicArray<std::string> agents;  // in file order = round-robin order
    DynamicArray<Task> tasks;          // in file order = vertex ids 0..n-1
};

class ScenarioError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Reads a whole scenario. Throws ScenarioError on malformed input.
Scenario parseScenario(std::istream& in);
