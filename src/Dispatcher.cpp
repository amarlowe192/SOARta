// Dispatcher.cpp - wires the data structures into the SOARta workflow.
//
// runWorkflow() does the work and records it in a WorkflowResult.
// runSoarta() prints that result as the command-line program's text.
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
    Deque<int> line;     // assigned tasks waiting for this agent
    int current = -1;    // task being worked on, -1 = idle
    int finishAt = 0;
    int busyTime = 0;
    int completed = 0;
};

std::size_t idx(int v) { return static_cast<std::size_t>(v); }

// ---- recording -----------------------------------------------------------

DynamicArray<int> dequeContents(const Deque<int>& line) {
    DynamicArray<int> items;
    for (std::size_t i = 0; i < line.size(); ++i) items.push_back(line[i]);
    return items;
}

// Reads a Queue front to back by draining a copy (the Queue has no iterator).
DynamicArray<int> queueContents(Queue<int> copy) {
    DynamicArray<int> items;
    while (!copy.empty()) items.push_back(copy.dequeue());
    return items;
}

AgentView viewOf(const AgentState& a) {
    AgentView v;
    v.line = dequeContents(a.line);
    v.current = a.current;
    v.finishAt = a.finishAt;
    v.busyTime = a.busyTime;
    v.completed = a.completed;
    return v;
}

void recordSnapshot(WorkflowResult& r, int time, const Queue<int>& ready,
                    const DynamicArray<AgentState>& agents, const CircularLinkedList<int>& roundRobin,
                    const DynamicArray<int>& finished) {
    Snapshot s;
    s.time = time;
    s.eventCount = r.events.size();
    s.ready = queueContents(ready);
    for (const AgentState& a : agents) s.agents.push_back(viewOf(a));
    s.nextAgent = roundRobin.peek();
    s.finished = finished;
    r.snapshots.push_back(s);
}

HashTableInfo describeTable(const HashTable<int>& table, const DynamicArray<std::string>& keys) {
    HashTableInfo info;
    info.entries = table.size();
    info.buckets = table.bucketCount();
    info.longestChain = table.longestChain();
    for (const std::string& key : keys) {
        info.bucketOf.push_back(static_cast<int>(HashTable<int>::hash(key) % table.bucketCount()));
    }
    return info;
}

// Drawing columns for the dependency graph: a task's layer is the length of
// the longest dependency path that leads to it, so every edge points to a
// later layer. Repeated relaxation over the edges (at most V passes). When
// there is a cycle, its closing edge is ignored so the cycle draws as a
// left-to-right chain plus one edge back.
DynamicArray<int> computeLayers(const Graph& g, const DynamicArray<int>& cycle) {
    const std::size_t n = g.vertexCount();
    DynamicArray<int> layer(n, 0);
    int skipFrom = -1, skipTo = -1;
    if (cycle.size() >= 2) {
        skipFrom = cycle[cycle.size() - 2];
        skipTo = cycle[0];
    }
    const int maxLayer = n == 0 ? 0 : static_cast<int>(n) - 1;
    for (std::size_t pass = 0; pass < n; ++pass) {
        bool changed = false;
        for (std::size_t u = 0; u < n; ++u) {
            for (int w : g.neighbors(static_cast<int>(u))) {
                if (static_cast<int>(u) == skipFrom && w == skipTo) continue;
                int want = layer[u] + 1;
                if (want > maxLayer) want = maxLayer;  // only reached if another cycle exists
                if (want > layer[idx(w)]) {
                    layer[idx(w)] = want;
                    changed = true;
                }
            }
        }
        if (!changed) break;
    }
    return layer;
}

// ---- simulation ----------------------------------------------------------

// Runs the event loop described in Dispatcher.h and records every event and
// a snapshot after each one.
void simulate(const Scenario& sc, const Graph& g, WorkflowResult& r) {
    DynamicArray<AgentState> agents(sc.agents.size());
    CircularLinkedList<int> roundRobin;
    for (std::size_t i = 0; i < sc.agents.size(); ++i) roundRobin.push_back(static_cast<int>(i));

    DynamicArray<int> unfinishedDeps = g.inDegrees();
    Queue<int> ready;
    for (std::size_t v = 0; v < sc.tasks.size(); ++v) {
        if (unfinishedDeps[v] == 0) ready.enqueue(static_cast<int>(v));
    }

    DynamicArray<int> finishOrder;
    int time = 0;
    recordSnapshot(r, time, ready, agents, roundRobin, finishOrder);
    while (true) {
        // 1. DONE
        for (std::size_t ai = 0; ai < agents.size(); ++ai) {
            AgentState& a = agents[ai];
            if (a.current == -1 || a.finishAt != time) continue;
            Event e;
            e.time = time;
            e.kind = EventKind::Done;
            e.task = a.current;
            e.agent = static_cast<int>(ai);
            finishOrder.push_back(a.current);
            ++a.completed;
            for (int next : g.neighbors(a.current)) {
                if (--unfinishedDeps[idx(next)] == 0) {
                    ready.enqueue(next);
                    e.released.push_back(next);
                }
            }
            a.current = -1;
            r.events.push_back(e);
            recordSnapshot(r, time, ready, agents, roundRobin, finishOrder);
        }
        if (finishOrder.size() == sc.tasks.size()) break;

        // 2. ASSIGN (round-robin; urgent tasks jump the line)
        while (!ready.empty()) {
            int task = ready.dequeue();
            int agent = roundRobin.next();
            AgentState& a = agents[idx(agent)];
            bool urgent = sc.tasks[idx(task)].urgent;
            if (urgent) a.line.push_front(task);
            else a.line.push_back(task);
            Event e;
            e.time = time;
            e.kind = EventKind::Assign;
            e.task = task;
            e.agent = agent;
            e.front = urgent;
            e.lineAfter = dequeContents(a.line);
            r.events.push_back(e);
            recordSnapshot(r, time, ready, agents, roundRobin, finishOrder);
        }

        // 3. START
        for (std::size_t ai = 0; ai < agents.size(); ++ai) {
            AgentState& a = agents[ai];
            if (a.current != -1 || a.line.empty()) continue;
            a.current = a.line.pop_front();
            const Task& t = sc.tasks[idx(a.current)];
            a.finishAt = time + t.duration;
            a.busyTime += t.duration;
            Event e;
            e.time = time;
            e.kind = EventKind::Start;
            e.task = a.current;
            e.agent = static_cast<int>(ai);
            e.endsAt = a.finishAt;
            r.events.push_back(e);
            recordSnapshot(r, time, ready, agents, roundRobin, finishOrder);
        }

        // Jump to the next moment something finishes.
        int next = INT_MAX;
        for (const AgentState& a : agents) {
            if (a.current != -1 && a.finishAt < next) next = a.finishAt;
        }
        if (next == INT_MAX) throw std::logic_error("simulation stalled with unfinished tasks");
        time = next;
    }

    r.makespan = time;
    r.completionOrder = finishOrder;
    for (const AgentState& a : agents) r.finalAgents.push_back(viewOf(a));
}

// ---- printing ------------------------------------------------------------

std::string pad(const std::string& s, std::size_t width) {
    return s.size() >= width ? s : s + std::string(width - s.size(), ' ');
}

std::string stamp(int t) { return "  " + pad("t=" + std::to_string(t), 6); }

std::string describeLine(const DynamicArray<int>& line, const Scenario& sc) {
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

void printTimeline(const WorkflowResult& r, std::ostream& out) {
    const Scenario& sc = r.scenario;
    const std::size_t w = r.nameWidth;
    out << "\nTimeline:\n";
    for (const Event& e : r.events) {
        const Task& t = sc.tasks[idx(e.task)];
        const std::string& agent = sc.agents[idx(e.agent)];
        out << stamp(e.time);
        switch (e.kind) {
            case EventKind::Done:
                out << "DONE    " << pad(t.name, w) << " on " << agent << "\n";
                break;
            case EventKind::Assign:
                out << "ASSIGN  " << pad(t.name, w) << " -> " << agent
                    << (e.front ? "  FRONT (urgent)" : "  back") << "  line now " << describeLine(e.lineAfter, sc) << "\n";
                break;
            case EventKind::Start:
                out << "START   " << pad(t.name, w) << " on " << agent << ", ends t=" << e.endsAt
                    << (t.file.empty() ? "" : "  (touches " + t.file + ")") << "\n";
                break;
        }
    }
}

void printSummary(const WorkflowResult& r, std::ostream& out) {
    const Scenario& sc = r.scenario;
    const std::size_t w = r.nameWidth;
    out << "\nSummary:\n";
    out << "  makespan:         " << r.makespan << " time units\n";
    out << "  tasks completed:  " << r.completionOrder.size() << "/" << sc.tasks.size() << "\n";
    out << "  completion order:";
    for (std::size_t i = 0; i < r.completionOrder.size(); ++i) {
        out << (i ? ", " : " ") << sc.tasks[idx(r.completionOrder[i])].name;
    }
    out << "\n  " << pad("agent", w) << "  tasks  busy  utilization\n";
    for (std::size_t i = 0; i < r.finalAgents.size(); ++i) {
        const AgentView& a = r.finalAgents[i];
        out << "  " << pad(sc.agents[i], w) << "  " << pad(std::to_string(a.completed), 5) << "  "
            << pad(std::to_string(a.busyTime), 4) << "  " << (a.busyTime * 100 / r.makespan) << "%\n";
    }
}

}  // namespace

WorkflowResult runWorkflow(std::istream& in, const std::string& label) {
    WorkflowResult r;
    auto fail = [&](const std::string& message, int code) {
        r.code = code;
        r.error = message;
        return r;
    };

    try {
        r.scenario = parseScenario(in);
    } catch (const ScenarioError& e) {
        return fail(label + ": " + e.what(), 1);
    }
    const Scenario& sc = r.scenario;
    if (sc.agents.empty()) return fail("no agents defined (add a line: agent <name>)", 1);
    if (sc.tasks.empty()) return fail("no tasks defined (add a line: task <name> <prio> <dur>)", 1);

    // Registries: name -> index. HashTable::insert rejects duplicates.
    HashTable<int> agentIndex;
    HashTable<int> taskIndex;
    DynamicArray<std::string> taskNames;
    for (std::size_t i = 0; i < sc.agents.size(); ++i) {
        if (!agentIndex.insert(sc.agents[i], static_cast<int>(i))) return fail("duplicate agent '" + sc.agents[i] + "'", 1);
        if (sc.agents[i].size() > r.nameWidth) r.nameWidth = sc.agents[i].size();
    }
    for (std::size_t i = 0; i < sc.tasks.size(); ++i) {
        if (!taskIndex.insert(sc.tasks[i].name, static_cast<int>(i))) return fail("duplicate task '" + sc.tasks[i].name + "'", 1);
        if (sc.tasks[i].name.size() > r.nameWidth) r.nameWidth = sc.tasks[i].name.size();
        taskNames.push_back(sc.tasks[i].name);
    }

    // Dependency graph: vertex i = task i, edge dep -> task.
    Graph g;
    for (std::size_t i = 0; i < sc.tasks.size(); ++i) g.addVertex();
    for (std::size_t i = 0; i < sc.tasks.size(); ++i) {
        for (const std::string& dep : sc.tasks[i].deps) {
            const int* from = taskIndex.find(dep);
            if (from == nullptr) return fail("task '" + sc.tasks[i].name + "' depends on unknown task '" + dep + "'", 1);
            g.addEdge(*from, static_cast<int>(i));
            r.edges.push_back(Edge{*from, static_cast<int>(i)});
        }
    }
    r.taskTable = describeTable(taskIndex, taskNames);
    r.agentTable = describeTable(agentIndex, sc.agents);

    const bool cyclic = findCycle(g, r.cycle);
    r.layer = computeLayers(g, r.cycle);
    if (cyclic) {
        std::string path;
        for (std::size_t i = 0; i < r.cycle.size(); ++i) path += (i ? " -> " : "") + sc.tasks[idx(r.cycle[i])].name;
        return fail("dependency cycle detected: " + path + " (each task must finish before the next, so none can start)", 2);
    }

    r.order = kahnOrder(g);
    simulate(sc, g, r);
    return r;
}

int runSoarta(std::istream& in, const std::string& label, std::ostream& out, std::ostream& err) {
    const WorkflowResult r = runWorkflow(in, label);
    auto fail = [&]() {
        out.flush();  // keep stdout/stderr in order when both go to one terminal
        err << "error: " << r.error << "\n";
        return r.code;
    };
    if (r.code == 1) return fail();

    const Scenario& sc = r.scenario;
    printHeader(sc, label, r.nameWidth, out);
    if (r.code == 2) {
        out << "Dependency check: FAILED\n";
        return fail();
    }
    out << "Dependency check: OK, no cycles (" << sc.tasks.size() << " tasks, " << r.edges.size()
        << " dependency edges)\n";

    out << "Valid order (Kahn):";
    for (std::size_t i = 0; i < r.order.size(); ++i) out << (i ? ", " : " ") << sc.tasks[idx(r.order[i])].name;
    out << "\n";

    printTimeline(r, out);
    printSummary(r, out);
    return 0;
}

std::string describeEvent(const WorkflowResult& r, const Event& e) {
    const std::string& task = r.scenario.tasks[idx(e.task)].name;
    const std::string& agent = r.scenario.agents[idx(e.agent)];
    switch (e.kind) {
        case EventKind::Done:
            return "DONE " + task + " on " + agent;
        case EventKind::Assign:
            return "ASSIGN " + task + " -> " + agent + (e.front ? " FRONT (urgent)" : " back");
        case EventKind::Start:
            return "START " + task + " on " + agent + ", ends t=" + std::to_string(e.endsAt);
    }
    return "";
}
