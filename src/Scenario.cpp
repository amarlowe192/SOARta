// Scenario.cpp - line-by-line parser for the scenario format (see Scenario.h).
#include "Scenario.h"

#include <sstream>

namespace {

// Names may use letters, digits, '_', '-' and '.'.
bool validName(const std::string& s) {
    if (s.empty()) return false;
    for (char c : s) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
                  c == '_' || c == '-' || c == '.';
        if (!ok) return false;
    }
    return true;
}

[[noreturn]] void fail(int line, const std::string& message) {
    throw ScenarioError("line " + std::to_string(line) + ": " + message);
}

int parseInt(const std::string& text, const char* what, int minimum, int line) {
    std::size_t used = 0;
    int value = 0;
    try {
        value = std::stoi(text, &used);
    } catch (const std::exception&) {
        used = 0;
    }
    if (used == 0 || used != text.size()) fail(line, std::string(what) + " '" + text + "' is not an integer");
    if (value < minimum) fail(line, std::string(what) + " must be >= " + std::to_string(minimum));
    return value;
}

void requireName(const std::string& name, const char* what, int line) {
    if (!validName(name)) fail(line, std::string("invalid ") + what + " name '" + name + "'");
}

}  // namespace

Scenario parseScenario(std::istream& in) {
    Scenario scenario;
    std::string raw;
    int lineNo = 0;
    while (std::getline(in, raw)) {
        ++lineNo;
        std::size_t hash = raw.find('#');
        if (hash != std::string::npos) raw.erase(hash);

        std::istringstream words(raw);
        DynamicArray<std::string> tok;
        std::string w;
        while (words >> w) tok.push_back(w);
        if (tok.empty()) continue;

        if (tok[0] == "agent") {
            if (tok.size() != 2) fail(lineNo, "expected: agent <name>");
            requireName(tok[1], "agent", lineNo);
            scenario.agents.push_back(tok[1]);
        } else if (tok[0] == "task") {
            if (tok.size() < 4) fail(lineNo, "expected: task <name> <priority> <duration> [options]");
            Task t;
            t.name = tok[1];
            requireName(t.name, "task", lineNo);
            t.priority = parseInt(tok[2], "priority", 0, lineNo);
            t.duration = parseInt(tok[3], "duration", 1, lineNo);
            for (std::size_t i = 4; i < tok.size(); ++i) {
                const std::string& opt = tok[i];
                if (opt == "urgent") {
                    t.urgent = true;
                } else if (opt.rfind("file=", 0) == 0 && opt.size() > 5) {
                    t.file = opt.substr(5);
                } else if (opt.rfind("deps=", 0) == 0) {
                    std::istringstream list(opt.substr(5));
                    std::string dep;
                    while (std::getline(list, dep, ',')) {
                        requireName(dep, "dependency", lineNo);
                        t.deps.push_back(dep);
                    }
                    if (t.deps.empty()) fail(lineNo, "deps= needs at least one task name");
                } else {
                    fail(lineNo, "unknown option '" + opt + "'");
                }
            }
            scenario.tasks.push_back(t);
        } else {
            fail(lineNo, "unknown keyword '" + tok[0] + "' (expected 'agent' or 'task')");
        }
    }
    return scenario;
}
