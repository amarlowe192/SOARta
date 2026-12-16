// test_workflow.cpp - checks the structured WorkflowResult that the GUI
// reads: events, per-event snapshots of the data structures, and summary.
#include <fstream>
#include <string>

#include "Dispatcher.h"
#include "TestRunner.h"

namespace {

WorkflowResult runScenarioFile(const std::string& name) {
    std::ifstream in(std::string(SOARTA_SCENARIO_DIR) + "/" + name);
    return runWorkflow(in, name);
}

std::string names(const WorkflowResult& r, const DynamicArray<int>& tasks) {
    std::string text;
    for (std::size_t i = 0; i < tasks.size(); ++i) {
        text += (i ? "," : "") + r.scenario.tasks[static_cast<std::size_t>(tasks[i])].name;
    }
    return text;
}

}  // namespace

TEST(workflow_one_snapshot_per_event_plus_start) {
    WorkflowResult r = runScenarioFile("basic.txt");
    CHECK_EQ(r.code, 0);
    CHECK_EQ(r.events.size(), static_cast<std::size_t>(21));
    CHECK_EQ(r.snapshots.size(), r.events.size() + 1);
    for (std::size_t i = 0; i < r.snapshots.size(); ++i) CHECK_EQ(r.snapshots[i].eventCount, i);
    CHECK_EQ(r.makespan, 12);
    CHECK_EQ(names(r, r.order), std::string("fetch,docs,parse,lint,compile,test,package"));
    CHECK_EQ(names(r, r.completionOrder), std::string("fetch,docs,lint,parse,compile,test,package"));
}

TEST(workflow_first_snapshot_holds_initial_ready_queue) {
    WorkflowResult r = runScenarioFile("urgent.txt");
    const Snapshot& s = r.snapshots[0];
    CHECK_EQ(s.time, 0);
    CHECK_EQ(names(r, s.ready), std::string("scan,build,docs,lint,report"));
    CHECK_EQ(s.nextAgent, 0);
    CHECK(s.agents[0].line.empty());
    CHECK_EQ(s.agents[0].current, -1);
}

TEST(workflow_snapshot_shows_urgent_task_at_front_of_line) {
    WorkflowResult r = runScenarioFile("urgent.txt");
    // Find the ASSIGN of hotfix and look at the snapshot right after it.
    std::size_t at = 0;
    for (std::size_t i = 0; i < r.events.size(); ++i) {
        const Event& e = r.events[i];
        if (e.kind == EventKind::Assign && r.scenario.tasks[static_cast<std::size_t>(e.task)].name == "hotfix") at = i;
    }
    const Event& e = r.events[at];
    CHECK_EQ(e.time, 1);
    CHECK(e.front);
    CHECK_EQ(describeEvent(r, e), std::string("ASSIGN hotfix -> alpha FRONT (urgent)"));
    const Snapshot& s = r.snapshots[at + 1];
    CHECK_EQ(names(r, s.agents[0].line), std::string("hotfix,docs,report"));
    CHECK_EQ(names(r, s.agents[1].line), std::string("lint,notes"));
    CHECK_EQ(s.nextAgent, 1);  // beta is next in the round-robin ring
    CHECK(s.ready.empty());
}

TEST(workflow_done_event_releases_dependents_into_ready_queue) {
    WorkflowResult r = runScenarioFile("urgent.txt");
    std::size_t at = 0;
    for (std::size_t i = 0; i < r.events.size(); ++i) {
        if (r.events[i].kind == EventKind::Done) {
            at = i;
            break;
        }
    }
    CHECK_EQ(names(r, r.events[at].released), std::string("notes,hotfix"));
    CHECK_EQ(names(r, r.snapshots[at + 1].ready), std::string("notes,hotfix"));
    CHECK_EQ(names(r, r.snapshots[at + 1].finished), std::string("scan"));
}

TEST(workflow_cycle_result_names_cycle_and_layers_it) {
    WorkflowResult r = runScenarioFile("cycle.txt");
    CHECK_EQ(r.code, 2);
    CHECK_EQ(names(r, r.cycle), std::string("a,b,c,a"));
    CHECK(r.events.empty());
    CHECK_EQ(r.edges.size(), static_cast<std::size_t>(5));
    // setup | a | b | c | final : the closing edge c -> a is drawn backwards.
    CHECK_EQ(r.layer[0], 0);
    CHECK_EQ(r.layer[1], 1);
    CHECK_EQ(r.layer[2], 2);
    CHECK_EQ(r.layer[3], 3);
    CHECK_EQ(r.layer[4], 4);
}

TEST(workflow_hash_table_info_matches_registry) {
    WorkflowResult r = runScenarioFile("basic.txt");
    CHECK_EQ(r.taskTable.entries, static_cast<std::size_t>(7));
    CHECK_EQ(r.taskTable.bucketOf.size(), static_cast<std::size_t>(7));
    CHECK(r.taskTable.buckets >= 8);
    for (int b : r.taskTable.bucketOf) CHECK(b >= 0 && static_cast<std::size_t>(b) < r.taskTable.buckets);
    CHECK_EQ(r.agentTable.entries, static_cast<std::size_t>(2));
}
