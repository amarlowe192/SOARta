// Dispatcher.cpp - wires the data structures into the SOARta workflow.
#include "Dispatcher.h"

#include <climits>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "CircularLinkedList.h"
#include "Deque.h"
#include "Graph.h"
#include "GraphAlgorithms.h"
#include "HashTable.h"
#include "Queue.h"
#include "Scenario.h"

namespace {

struct AgentState {
    std::string name;
    Deque<int> line;     // assigned tasks waiting for this agent
    int current = -1;    // task being worked on, -1 = idle
    int finishAt = 0;
    int busyTime = 0;
    int completed = 0;
};

std::size_t idx(int v) { return static_cast<std::size_t>(v); }

std::string pad(const std::string& s, std::size_t width) {
    return s.size() >= width ? s : s + std::string(width - s.size(), ' ');
}

std::string stamp(int t) { return "  " + pad("t=" + std::to_string(t), 6); }

std::string describeLine(const Deque<int>& line, const Scenario& sc) {
    std::string text = "[";
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (i > 0) text += ", ";
        text += sc.tasks[idx(line[i])].name;
    }
    return text + "]";
}

void printHeader(const Scenario& sc, const std::string& label, std::size_t w, std::ostream& out) {
    out << "SOARta (checkpoint) - scenario: " << label << "\n";
    out << "Agents (" << sc.agents.size() << ", round-robin order):";
    for (std::size_t i = 0; i < sc.agents.size(); ++i) out << (i ? ", " : " ") << sc.agents[i];
    out << "\nTasks (" << sc.tasks.size() << "):\n";
    DynamicArray<std::string> deps(sc.tasks.size(), "-");
    std::size_t depsWidth = 4;  // at least as wide as the "deps" heading
    for (std::size_t k = 0; k < sc.tasks.size(); ++k) {
        const Task& t = sc.tasks[k];
        if (!t.deps.empty()) deps[k] = "";
        for (std::size_t i = 0; i < t.deps.size(); ++i) deps[k] += (i ? "," : "") + t.deps[i];
        if (deps[k].size() > depsWidth) depsWidth = deps[k].size();
    }
    out << "  " << pad("name", w) << "  prio  dur  urgent  " << pad("deps", depsWidth) << "  file\n";
    for (std::size_t k = 0; k < sc.tasks.size(); ++k) {
        const Task& t = sc.tasks[k];
        out << "  " << pad(t.name, w) << "  " << pad(std::to_string(t.priority), 4) << "  "
            << pad(std::to_string(t.duration), 3) << "  " << pad(t.urgent ? "yes" : "no", 6) << "  "
            << pad(deps[k], depsWidth) << "  " << (t.file.empty() ? "-" : t.file) << "\n";
    }
}

// Runs the event loop described in Dispatcher.h. Returns the makespan.
int simulate(const Scenario& sc, const Graph& g, std::size_t w, std::ostream& out) {
    DynamicArray<AgentState> agents;
    CircularLinkedList<int> roundRobin;
    for (std::size_t i = 0; i < sc.agents.size(); ++i) {
        AgentState a;
        a.name = sc.agents[i];
        agents.push_back(a);
        roundRobin.push_back(static_cast<int>(i));
    }

    DynamicArray<int> unfinishedDeps = g.inDegrees();
    Queue<int> ready;
    for (std::size_t v = 0; v < sc.tasks.size(); ++v) {
        if (unfinishedDeps[v] == 0) ready.enqueue(static_cast<int>(v));
    }

    DynamicArray<int> finishOrder;
    int time = 0;
    out << "\nTimeline:\n";
    while (true) {
        // 1. DONE
        for (AgentState& a : agents) {
            if (a.current == -1 || a.finishAt != time) continue;
            out << stamp(time) << "DONE    " << pad(sc.tasks[idx(a.current)].name, w) << " on " << a.name << "\n";
            finishOrder.push_back(a.current);
            ++a.completed;
            for (int next : g.neighbors(a.current)) {
                if (--unfinishedDeps[idx(next)] == 0) ready.enqueue(next);
            }
            a.current = -1;
        }
        if (finishOrder.size() == sc.tasks.size()) break;

        // 2. ASSIGN (round-robin; urgent tasks jump the line)
        while (!ready.empty()) {
            int task = ready.dequeue();
            AgentState& a = agents[idx(roundRobin.next())];
            bool urgent = sc.tasks[idx(task)].urgent;
            if (urgent) a.line.push_front(task);
            else a.line.push_back(task);
            out << stamp(time) << "ASSIGN  " << pad(sc.tasks[idx(task)].name, w) << " -> " << a.name
                << (urgent ? "  FRONT (urgent)" : "  back") << "  line now " << describeLine(a.line, sc) << "\n";
        }

        // 3. START
        for (AgentState& a : agents) {
            if (a.current != -1 || a.line.empty()) continue;
            a.current = a.line.pop_front();
            const Task& t = sc.tasks[idx(a.current)];
            a.finishAt = time + t.duration;
            a.busyTime += t.duration;
            out << stamp(time) << "START   " << pad(t.name, w) << " on " << a.name << ", ends t=" << a.finishAt
                << (t.file.empty() ? "" : "  (touches " + t.file + ")") << "\n";
        }

        // Jump to the next moment something finishes.
        int next = INT_MAX;
        for (const AgentState& a : agents) {
            if (a.current != -1 && a.finishAt < next) next = a.finishAt;
        }
        if (next == INT_MAX) throw std::logic_error("simulation stalled with unfinished tasks");
        time = next;
    }

    out << "\nSummary:\n";
    out << "  makespan:         " << time << " time units\n";
    out << "  tasks completed:  " << finishOrder.size() << "/" << sc.tasks.size() << "\n";
    out << "  completion order:";
    for (std::size_t i = 0; i < finishOrder.size(); ++i) out << (i ? ", " : " ") << sc.tasks[idx(finishOrder[i])].name;
    out << "\n  " << pad("agent", w) << "  tasks  busy  utilization\n";
    for (const AgentState& a : agents) {
        out << "  " << pad(a.name, w) << "  " << pad(std::to_string(a.completed), 5) << "  "
            << pad(std::to_string(a.busyTime), 4) << "  " << (a.busyTime * 100 / time) << "%\n";
    }
    return time;
}

}  // namespace

int runSoarta(std::istream& in, const std::string& label, std::ostream& out, std::ostream& err) {
    auto fail = [&](const std::string& message, int code) {
        out.flush();  // keep stdout/stderr in order when both go to one terminal
        err << "error: " << message << "\n";
        return code;
    };

    Scenario sc;
    try {
        sc = parseScenario(in);
    } catch (const ScenarioError& e) {
        return fail(label + ": " + e.what(), 1);
    }
    if (sc.agents.empty()) return fail("no agents defined (add a line: agent <name>)", 1);
    if (sc.tasks.empty()) return fail("no tasks defined (add a line: task <name> <prio> <dur>)", 1);

    // Registries: name -> index. HashTable::insert rejects duplicates.
    HashTable<int> agentIndex;
    HashTable<int> taskIndex;
    std::size_t w = 5;  // column width = longest name, at least "agent"
    for (std::size_t i = 0; i < sc.agents.size(); ++i) {
        if (!agentIndex.insert(sc.agents[i], static_cast<int>(i))) return fail("duplicate agent '" + sc.agents[i] + "'", 1);
        if (sc.agents[i].size() > w) w = sc.agents[i].size();
    }
    for (std::size_t i = 0; i < sc.tasks.size(); ++i) {
        if (!taskIndex.insert(sc.tasks[i].name, static_cast<int>(i))) return fail("duplicate task '" + sc.tasks[i].name + "'", 1);
        if (sc.tasks[i].name.size() > w) w = sc.tasks[i].name.size();
    }

    // Dependency graph: vertex i = task i, edge dep -> task.
    Graph g;
    for (std::size_t i = 0; i < sc.tasks.size(); ++i) g.addVertex();
    for (std::size_t i = 0; i < sc.tasks.size(); ++i) {
        for (const std::string& dep : sc.tasks[i].deps) {
            const int* from = taskIndex.find(dep);
            if (from == nullptr) return fail("task '" + sc.tasks[i].name + "' depends on unknown task '" + dep + "'", 1);
            g.addEdge(*from, static_cast<int>(i));
        }
    }

    printHeader(sc, label, w, out);

    DynamicArray<int> cycle;
    if (findCycle(g, cycle)) {
        std::string path;
        for (std::size_t i = 0; i < cycle.size(); ++i) path += (i ? " -> " : "") + sc.tasks[idx(cycle[i])].name;
        out << "Dependency check: FAILED\n";
        return fail("dependency cycle detected: " + path + " (each task must finish before the next, so none can start)", 2);
    }
    out << "Dependency check: OK, no cycles (" << g.vertexCount() << " tasks, " << g.edgeCount() << " dependency edges)\n";

    DynamicArray<int> order = kahnOrder(g);
    out << "Valid order (Kahn):";
    for (std::size_t i = 0; i < order.size(); ++i) out << (i ? ", " : " ") << sc.tasks[idx(order[i])].name;
    out << "\n";

    simulate(sc, g, w, out);
    return 0;
}
