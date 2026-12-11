// test_end_to_end.cpp - runs the whole SOARta workflow on scenario files and
// on small inline scenarios, checking exact timelines and error handling.
#include <fstream>
#include <sstream>
#include <string>

#include "Dispatcher.h"
#include "TestRunner.h"

namespace {

struct RunResult {
    int code = -1;
    std::string out;
    std::string err;
};

RunResult runStream(std::istream& in, const std::string& label) {
    std::ostringstream out, err;
    RunResult r;
    r.code = runSoarta(in, label, out, err);
    r.out = out.str();
    r.err = err.str();
    return r;
}

RunResult runFile(const std::string& name) {
    std::ifstream in(std::string(SOARTA_SCENARIO_DIR) + "/" + name);
    if (!in) {
        RunResult missing;
        missing.err = "test could not open " + name;
        return missing;
    }
    return runStream(in, name);
}

RunResult runText(const std::string& text) {
    std::istringstream in(text);
    return runStream(in, "inline");
}

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

// Everything from "Timeline:" to the end of the output.
std::string fromTimeline(const std::string& out) {
    std::size_t at = out.find("Timeline:");
    return at == std::string::npos ? "(no timeline)" : out.substr(at);
}

}  // namespace

TEST(e2e_basic_exact_timeline) {
    RunResult r = runFile("basic.txt");
    CHECK_EQ(r.code, 0);
    CHECK_EQ(r.err, std::string(""));
    CHECK(contains(r.out, "Dependency check: OK, no cycles (7 tasks, 7 dependency edges)\n"));
    CHECK(contains(r.out, "Valid order (Kahn): fetch, docs, parse, lint, compile, test, package\n"));
    const std::string expected =
        "Timeline:\n"
        "  t=0   ASSIGN  fetch   -> alpha  back  line now [fetch]\n"
        "  t=0   ASSIGN  docs    -> beta  back  line now [docs]\n"
        "  t=0   START   fetch   on alpha, ends t=2\n"
        "  t=0   START   docs    on beta, ends t=3  (touches docs/guide.md)\n"
        "  t=2   DONE    fetch   on alpha\n"
        "  t=2   ASSIGN  parse   -> alpha  back  line now [parse]\n"
        "  t=2   ASSIGN  lint    -> beta  back  line now [lint]\n"
        "  t=2   START   parse   on alpha, ends t=5  (touches src/parser.cpp)\n"
        "  t=3   DONE    docs    on beta\n"
        "  t=3   START   lint    on beta, ends t=4\n"
        "  t=4   DONE    lint    on beta\n"
        "  t=5   DONE    parse   on alpha\n"
        "  t=5   ASSIGN  compile -> alpha  back  line now [compile]\n"
        "  t=5   START   compile on alpha, ends t=9  (touches src/main.cpp)\n"
        "  t=9   DONE    compile on alpha\n"
        "  t=9   ASSIGN  test    -> beta  back  line now [test]\n"
        "  t=9   START   test    on beta, ends t=11\n"
        "  t=11  DONE    test    on beta\n"
        "  t=11  ASSIGN  package -> alpha  back  line now [package]\n"
        "  t=11  START   package on alpha, ends t=12\n"
        "  t=12  DONE    package on alpha\n"
        "\n"
        "Summary:\n"
        "  makespan:         12 time units\n"
        "  tasks completed:  7/7\n"
        "  completion order: fetch, docs, lint, parse, compile, test, package\n"
        "  agent    tasks  busy  utilization\n"
        "  alpha    4      10    83%\n"
        "  beta     3      6     50%\n";
    CHECK_EQ(fromTimeline(r.out), expected);
}

TEST(e2e_urgent_task_jumps_line) {
    RunResult r = runFile("urgent.txt");
    CHECK_EQ(r.code, 0);
    const std::string expected =
        "Timeline:\n"
        "  t=0   ASSIGN  scan   -> alpha  back  line now [scan]\n"
        "  t=0   ASSIGN  build  -> beta  back  line now [build]\n"
        "  t=0   ASSIGN  docs   -> alpha  back  line now [scan, docs]\n"
        "  t=0   ASSIGN  lint   -> beta  back  line now [build, lint]\n"
        "  t=0   ASSIGN  report -> alpha  back  line now [scan, docs, report]\n"
        "  t=0   START   scan   on alpha, ends t=1\n"
        "  t=0   START   build  on beta, ends t=4\n"
        "  t=1   DONE    scan   on alpha\n"
        "  t=1   ASSIGN  notes  -> beta  back  line now [lint, notes]\n"
        "  t=1   ASSIGN  hotfix -> alpha  FRONT (urgent)  line now [hotfix, docs, report]\n"
        "  t=1   START   hotfix on alpha, ends t=3  (touches src/server.cpp)\n"
        "  t=3   DONE    hotfix on alpha\n"
        "  t=3   START   docs   on alpha, ends t=6\n"
        "  t=4   DONE    build  on beta\n"
        "  t=4   START   lint   on beta, ends t=7\n"
        "  t=6   DONE    docs   on alpha\n"
        "  t=6   START   report on alpha, ends t=8\n"
        "  t=7   DONE    lint   on beta\n"
        "  t=7   START   notes  on beta, ends t=8\n"
        "  t=8   DONE    report on alpha\n"
        "  t=8   DONE    notes  on beta\n"
        "\n"
        "Summary:\n"
        "  makespan:         8 time units\n"
        "  tasks completed:  7/7\n"
        "  completion order: scan, hotfix, build, docs, lint, report, notes\n"
        "  agent   tasks  busy  utilization\n"
        "  alpha   4      8     100%\n"
        "  beta    3      8     100%\n";
    CHECK_EQ(fromTimeline(r.out), expected);
}

TEST(e2e_cycle_rejected_naming_the_cycle) {
    RunResult r = runFile("cycle.txt");
    CHECK_EQ(r.code, 2);
    CHECK(contains(r.out, "Dependency check: FAILED\n"));
    CHECK(!contains(r.out, "Timeline:"));
    CHECK_EQ(r.err, std::string("error: dependency cycle detected: a -> b -> c -> a "
                                "(each task must finish before the next, so none can start)\n"));
}

TEST(e2e_same_input_same_output) {
    RunResult first = runFile("urgent.txt");
    RunResult second = runFile("urgent.txt");
    CHECK_EQ(first.out, second.out);
    CHECK(!first.out.empty());
}

TEST(e2e_self_dependency_is_a_cycle) {
    RunResult r = runText("agent a\ntask x 1 1 deps=x\n");
    CHECK_EQ(r.code, 2);
    CHECK(contains(r.err, "dependency cycle detected: x -> x"));
}

TEST(e2e_bad_input_exits_1_with_message) {
    RunResult unknown = runText("agent a\ntask x 1 1 deps=ghost\n");
    CHECK_EQ(unknown.code, 1);
    CHECK_EQ(unknown.err, std::string("error: task 'x' depends on unknown task 'ghost'\n"));

    RunResult dupTask = runText("agent a\ntask x 1 1\ntask x 2 2\n");
    CHECK_EQ(dupTask.code, 1);
    CHECK_EQ(dupTask.err, std::string("error: duplicate task 'x'\n"));

    RunResult dupAgent = runText("agent a\nagent a\ntask x 1 1\n");
    CHECK_EQ(dupAgent.code, 1);
    CHECK_EQ(dupAgent.err, std::string("error: duplicate agent 'a'\n"));

    RunResult noAgents = runText("task x 1 1\n");
    CHECK_EQ(noAgents.code, 1);
    CHECK(contains(noAgents.err, "no agents defined"));

    RunResult noTasks = runText("agent a\n");
    CHECK_EQ(noTasks.code, 1);
    CHECK(contains(noTasks.err, "no tasks defined"));

    RunResult parse = runText("agent a\ntask x one 1\n");
    CHECK_EQ(parse.code, 1);
    CHECK_EQ(parse.err, std::string("error: inline: line 2: priority 'one' is not an integer\n"));
}
