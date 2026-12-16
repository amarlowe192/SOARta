// main.cpp - SOARta demo window (target soarta_gui).
// ---------------------------------------------------------------------------
// Shows one scenario at a time. The window does NOT schedule anything: it
// calls runWorkflow() (src/Dispatcher.cpp, the same code the command-line
// program uses) and then draws the WorkflowResult it gets back:
//   - the dependency Graph, in layers, with a cycle drawn in red;
//   - a timeline with one row per agent;
//   - at the selected step: the ready Queue, each agent's Deque line, the
//     CircularLinkedList cursor (whose turn is next), the task HashTable,
//     the event log and the summary.
//
// usage: soarta_gui [--scenario basic|urgent|cycle|<file>] [--step N | --time T]
//                   [--screenshot out.png] [--size 1280x800]
//   --screenshot draws one frame at the chosen step, saves it and exits.
//
// Keys: Space play/pause, Right/Left step, Home/End first/last, 1/2/3 scenario.
// ---------------------------------------------------------------------------
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#include "Dispatcher.h"
#include "DynamicArray.h"
#include "Theme.h"
#include "raylib.h"

using namespace ui;

namespace {

constexpr float kHeaderH = 104.0f;
constexpr float kGap = 12.0f;
constexpr float kMargin = 16.0f;
constexpr float kPlaySeconds = 0.7f;  // time between steps while playing

std::size_t uz(int v) { return static_cast<std::size_t>(v); }
int ri(float v) { return static_cast<int>(std::lround(v)); }
float fl(std::size_t v) { return static_cast<float>(v); }
float fl(int v) { return static_cast<float>(v); }
float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
Color alpha(Color c, unsigned char a) { return Color{c.r, c.g, c.b, a}; }

struct ScenarioChoice {
    const char* label;
    const char* key;
    const char* file;
};
const ScenarioChoice kScenarios[] = {
    {"Basic", "basic", "basic.txt"},
    {"Urgent", "urgent", "urgent.txt"},
    {"Cycle", "cycle", "cycle.txt"},
};
constexpr int kScenarioCount = 3;

enum class TaskState { Waiting, Ready, Queued, Running, Done };

// Where each task ran, read from its START event.
struct TaskRun {
    int startEvent = -1;
    int agent = -1;
    int start = 0;
    int end = 0;
};

struct App {
    std::string scenarioDir;
    int scenario = 1;     // tab index, -1 for a file given on the command line
    std::string label;    // shown in the header
    WorkflowResult r;
    DynamicArray<TaskRun> runs;
    std::size_t step = 0;  // index into r.snapshots
    bool playing = false;
    float playClock = 0.0f;
    bool dragging = false;
};

bool contains(const DynamicArray<int>& items, int v) {
    for (int x : items) {
        if (x == v) return true;
    }
    return false;
}

const std::string& taskName(const App& app, int t) { return app.r.scenario.tasks[uz(t)].name; }

std::string monogram(const std::string& name) {
    std::string m;
    for (std::size_t i = 0; i < name.size() && m.size() < 2; ++i) {
        char c = name[i];
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        m += c;
    }
    return m;
}

std::size_t snapshotCount(const App& app) { return app.r.code == 0 ? app.r.snapshots.size() : 0; }

const Snapshot* currentSnapshot(const App& app) {
    return app.r.code == 0 && app.step < app.r.snapshots.size() ? &app.r.snapshots[app.step] : nullptr;
}

// The event that produced the current snapshot (none at step 0).
const Event* latestEvent(const App& app) {
    const Snapshot* s = currentSnapshot(app);
    if (s == nullptr || s->eventCount == 0) return nullptr;
    return &app.r.events[s->eventCount - 1];
}

TaskState stateOf(const Snapshot& s, int task) {
    if (contains(s.finished, task)) return TaskState::Done;
    for (const AgentView& a : s.agents) {
        if (a.current == task) return TaskState::Running;
        if (contains(a.line, task)) return TaskState::Queued;
    }
    if (contains(s.ready, task)) return TaskState::Ready;
    return TaskState::Waiting;
}

int runningAgent(const Snapshot& s, int task) {
    for (std::size_t i = 0; i < s.agents.size(); ++i) {
        if (s.agents[i].current == task) return static_cast<int>(i);
    }
    return -1;
}

// ---- loading ---------------------------------------------------------------

std::string findScenarioDir() {
    const char* candidates[] = {"scenarios", "../scenarios", "../../scenarios",
#ifdef SOARTA_SCENARIO_DIR
                                SOARTA_SCENARIO_DIR
#endif
    };
    for (const char* dir : candidates) {
        std::string probe = std::string(dir) + "/basic.txt";
        if (FileExists(probe.c_str())) return dir;
    }
    return "scenarios";
}

void loadFile(App& app, const std::string& path, const std::string& label, int tab) {
    app.scenario = tab;
    app.label = label;
    std::ifstream in(path);
    if (!in) {
        app.r = WorkflowResult();
        app.r.code = 1;
        app.r.error = "cannot open scenario file '" + path + "'";
    } else {
        app.r = runWorkflow(in, label);
    }
    app.runs = DynamicArray<TaskRun>(app.r.scenario.tasks.size());
    for (std::size_t i = 0; i < app.r.events.size(); ++i) {
        const Event& e = app.r.events[i];
        if (e.kind != EventKind::Start) continue;
        TaskRun& run = app.runs[uz(e.task)];
        run.startEvent = static_cast<int>(i);
        run.agent = e.agent;
        run.start = e.time;
        run.end = e.endsAt;
    }
    app.step = 0;
    app.playing = false;
    app.playClock = 0.0f;
}

void loadScenario(App& app, int tab) {
    loadFile(app, app.scenarioDir + "/" + kScenarios[tab].file, std::string("scenarios/") + kScenarios[tab].file, tab);
}

// Last snapshot whose time is <= t.
std::size_t stepAtTime(const App& app, int t) {
    std::size_t best = 0;
    for (std::size_t i = 0; i < snapshotCount(app); ++i) {
        if (app.r.snapshots[i].time <= t) best = i;
    }
    return best;
}

void setStep(App& app, long long step) {
    const std::size_t n = snapshotCount(app);
    if (n == 0) return;
    if (step < 0) step = 0;
    if (step >= static_cast<long long>(n)) step = static_cast<long long>(n) - 1;
    app.step = static_cast<std::size_t>(step);
}

// ---- small drawing helpers ---------------------------------------------------

// Word-wraps `s` into `width`; returns the height used.
float wrapped(const std::string& s, float x, float y, float width, float size, Color color, Face face = Face::Regular,
              float lineGap = 4.0f, int maxLines = 99) {
    std::string line, word;
    float cy = y;
    int lines = 0;
    auto flush = [&]() {
        if (lines < maxLines) text(line, x, cy, size, color, face);
        cy += size + lineGap;
        ++lines;
        line.clear();
    };
    for (std::size_t i = 0; i <= s.size(); ++i) {
        if (i == s.size() || s[i] == ' ') {
            std::string candidate = line.empty() ? word : line + " " + word;
            if (!line.empty() && textWidth(candidate, size, face) > width) {
                flush();
                line = word;
            } else {
                line = candidate;
            }
            word.clear();
        } else {
            word += s[i];
        }
    }
    if (!line.empty()) flush();
    return cy - y;
}

void avatar(float x, float y, float size, int agent, const std::string& name) {
    Pair c = agentColors(agent);
    roundedRect(Rectangle{x, y, size, size}, size * 0.36f, c.bg);
    roundedOutline(Rectangle{x, y, size, size}, size * 0.36f, 1.0f, alpha(c.fg, 40));
    std::string m = monogram(name);
    float ts = size * 0.42f;
    text(m, x + (size - textWidth(m, ts, Face::Bold)) / 2, y + (size - ts) / 2 - 1, ts, c.fg, Face::Bold);
}

void urgentBadge(float cx, float cy) {
    DrawCircleV(Vector2{cx, cy}, 7.0f, kErr);
    text("!", cx - textWidth("!", 11, Face::Bold) / 2, cy - 7.5f, 11, kSurface, Face::Bold);
}

// A task chip. Returns its width.
float taskChip(const App& app, float x, float y, int task, Color fg, Color bg, bool highlight, bool draw = true) {
    const Task& t = app.r.scenario.tasks[uz(task)];
    const float size = 13;
    float w = pill(0, 0, t.name, size, fg, bg, Face::Semibold, false) + (t.urgent ? 10.0f : 0.0f);
    if (!draw) return w;
    const float h = pillHeight(size);
    if (highlight) roundedRect(Rectangle{x - 3, y - 3, w + 6, h + 6}, (h + 6) / 2, Color{79, 70, 229, 45});
    roundedRect(Rectangle{x, y, w, h}, h / 2, bg);
    roundedOutline(Rectangle{x, y, w, h}, h / 2, highlight ? 2.0f : 1.0f, highlight ? kAccent : alpha(fg, 50));
    text(t.name, x + std::round(size * 0.75f), y + (h - size) / 2 - 1, size, fg, Face::Semibold);
    if (t.urgent) urgentBadge(x + w - 2, y + 1);
    return w;
}

void stateColors(TaskState s, Color& fg, Color& bg) {
    switch (s) {
        case TaskState::Waiting: fg = kMuted; bg = kSurface; break;
        case TaskState::Ready: fg = kInfo; bg = kInfoBg; break;
        case TaskState::Queued: fg = kLead; bg = kLeadBg; break;
        case TaskState::Running: fg = kText; bg = kSurface2; break;
        case TaskState::Done: fg = kOk; bg = kOkBg; break;
    }
}

void emptyNote(Rectangle area, float y, const std::string& message) {
    wrapped(message, area.x + 20, y + 6, area.width - 40, 13, kMuted);
}

// ---- layout ------------------------------------------------------------------

struct Layout {
    Rectangle graph, timeline, queue, ring, hash, lines, log, summary;
};

Layout computeLayout(float W, float H) {
    Layout L;
    const float top = kHeaderH + kGap + 4;
    const float right = clampf(W * 0.34f, 380.0f, 520.0f);
    const float left = W - 2 * kMargin - kGap - right;
    const float avail = H - top - kMargin - 2 * kGap;
    const float gH = std::round(avail * 0.40f), tH = std::round(avail * 0.27f), bH = avail - gH - tH;
    const float lx = kMargin, rx = kMargin + left + kGap;
    L.graph = Rectangle{lx, top, left, gH};
    L.timeline = Rectangle{lx, top + gH + kGap, left, tH};
    const float row = left - 2 * kGap;
    const float qW = std::round(row * 0.37f), rW = std::round(row * 0.26f), hW = row - qW - rW;
    const float by = top + gH + tH + 2 * kGap;
    L.queue = Rectangle{lx, by, qW, bH};
    L.ring = Rectangle{lx + qW + kGap, by, rW, bH};
    L.hash = Rectangle{lx + qW + rW + 2 * kGap, by, hW, bH};
    const float lH = std::round(avail * 0.36f), eH = std::round(avail * 0.29f), sH = avail - lH - eH;
    L.lines = Rectangle{rx, top, right, lH};
    L.log = Rectangle{rx, top + lH + kGap, right, eH};
    L.summary = Rectangle{rx, top + lH + eH + 2 * kGap, right, sH};
    return L;
}

// ---- header: brand, scenario tabs, playback controls, time slider ---------------

void drawSlider(App& app, float x, float cy, float width) {
    const std::size_t n = snapshotCount(app);
    const bool enabled = n > 1;
    roundedRect(Rectangle{x, cy - 3, width, 6}, 3, kTrack);
    if (!enabled) return;
    const float frac = fl(app.step) / fl(n - 1);
    const float fx = x + width * frac;
    if (fx > x + 1) roundedRect(Rectangle{x, cy - 3, fx - x, 6}, 3, kAccent);

    // A tick and a label where each new time value starts.
    float lastLabelEnd = -1000.0f;
    for (std::size_t i = 0; i < n; ++i) {
        if (i > 0 && app.r.snapshots[i].time == app.r.snapshots[i - 1].time) continue;
        float tx = x + width * fl(i) / fl(n - 1);
        DrawRectangle(ri(tx), ri(cy + 5), 1, 5, kLineStrong);
        std::string label = "t=" + std::to_string(app.r.snapshots[i].time);
        float lw = textWidth(label, 12);
        if (tx - lw / 2 > lastLabelEnd + 6) {
            text(label, tx - lw / 2, cy + 11, 12, kMuted);
            lastLabelEnd = tx + lw / 2;
        }
    }
    DrawCircleV(Vector2{fx, cy + 1}, 10, Color{27, 33, 64, 25});
    DrawCircleV(Vector2{fx, cy}, 9, kSurface);
    DrawRing(Vector2{fx, cy}, 7, 9, 0, 360, 32, kAccent);

    Rectangle hit{x - 10, cy - 12, width + 20, 26};
    const Vector2 m = GetMousePosition();
    if (CheckCollisionPointRec(m, hit)) wantHand();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(m, hit)) app.dragging = true;
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) app.dragging = false;
    if (app.dragging) {
        float f = clampf((m.x - x) / width, 0.0f, 1.0f);
        setStep(app, std::lround(f * fl(n - 1)));
        app.playing = false;
    }
}

void drawHeader(App& app, float W) {
    DrawRectangle(0, 0, ri(W), ri(kHeaderH), Color{255, 255, 255, 190});
    DrawRectangle(0, ri(kHeaderH), ri(W), 1, kLine);
    DrawRectangleGradientV(0, ri(kHeaderH) + 1, ri(W), 12, Color{27, 33, 64, 12}, Color{27, 33, 64, 0});

    // Row 1: brand and scenario path; status on the right.
    brandMark(24, 15, 26);
    text("SOARta", 60, 15, 20, kText, Face::Bold);
    float x = 60 + textWidth("SOARta", 20, Face::Bold) + 22;
    text("Multi-agent task scheduler " + std::string(dot()) + " CS 210 data structures demo", x, 10, 15, kText,
         Face::Semibold);
    text(app.label, x, 31, 12, kMuted, Face::Mono);

    float rx = W - 24;
    const WorkflowResult& r = app.r;
    std::string facts;
    if (r.code != 1) {
        facts = std::to_string(r.scenario.tasks.size()) + " tasks " + dot() + " " +
                std::to_string(r.scenario.agents.size()) + " agents " + dot() + " " + std::to_string(r.edges.size()) +
                " edges";
    }
    std::string status = r.code == 0 ? "Dependency check OK" : (r.code == 2 ? "Cycle found" : "Input error");
    Color sfg = r.code == 0 ? kOk : kErr, sbg = r.code == 0 ? kOkBg : kErrBg;
    float sw = pill(0, 0, status, 12, sfg, sbg, Face::Semibold, false);
    rx -= sw;
    pill(rx, 16, status, 12, sfg, sbg, Face::Semibold);
    if (!facts.empty()) {
        float fw = pill(0, 0, facts, 12, kText, kSurface, Face::Regular, false);
        rx -= fw + 8;
        pill(rx, 16, facts, 12, kText, kSurface, Face::Regular);
        roundedOutline(Rectangle{rx, 16, fw, pillHeight(12)}, pillHeight(12) / 2, 1.0f, kLine);
    }
    std::string keys = "Space play " + std::string(dot()) + " Left/Right step " + dot() + " 1 2 3 scenario";
    float kw = textWidth(keys, 12);
    if (rx - kw - 20 > x + textWidth("Multi-agent task scheduler - CS 210 data structures demo", 15, Face::Semibold)) {
        text(keys, rx - kw - 16, 19, 12, kMuted);
    }

    // Row 2: scenario tabs (SOAR pill tabs).
    const float ty = 58, th = 34;
    float tabsW = 6;
    for (int i = 0; i < kScenarioCount; ++i) tabsW += textWidth(kScenarios[i].label, 14, Face::Semibold) + 32 + 4;
    roundedRect(Rectangle{24, ty, tabsW, th}, th / 2, kSurface2);
    float tx = 27;
    for (int i = 0; i < kScenarioCount; ++i) {
        float w = textWidth(kScenarios[i].label, 14, Face::Semibold) + 32;
        Rectangle tab{tx, ty + 3, w, th - 6};
        bool selected = app.scenario == i;
        bool over = CheckCollisionPointRec(GetMousePosition(), tab);
        if (selected) {
            roundedRect(Rectangle{tab.x, tab.y + 1, tab.width, tab.height}, tab.height / 2, Color{27, 33, 64, 14});
            roundedRect(tab, tab.height / 2, kSurface);
            roundedOutline(tab, tab.height / 2, 1.0f, kLeadRing);
        } else if (over) {
            roundedRect(tab, tab.height / 2, kHover);
        }
        if (over) wantHand();
        text(kScenarios[i].label, tab.x + 16, tab.y + (tab.height - 14) / 2 - 1, 14, selected ? kLead : kText,
             Face::Semibold);
        if (over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && !selected) loadScenario(app, i);
        tx += w + 4;
    }

    // Playback controls.
    const bool can = snapshotCount(app) > 1;
    float bx = 24 + tabsW + 24;
    if (iconButton(Rectangle{bx, ty, 88, th}, kIconBack, false, can && app.step > 0, "Back")) {
        setStep(app, static_cast<long long>(app.step) - 1);
        app.playing = false;
    }
    bx += 88 + 8;
    if (iconButton(Rectangle{bx, ty, 96, th}, app.playing ? kIconPause : kIconPlay, true, can,
                   app.playing ? "Pause" : "Play")) {
        if (!app.playing && app.step + 1 >= snapshotCount(app)) app.step = 0;
        app.playing = !app.playing;
        app.playClock = 0.0f;
    }
    bx += 96 + 8;
    if (iconButton(Rectangle{bx, ty, 88, th}, kIconStep, false, can && app.step + 1 < snapshotCount(app), "Step")) {
        setStep(app, static_cast<long long>(app.step) + 1);
        app.playing = false;
    }
    bx += 88 + 24;

    // Time readout and slider.
    const Snapshot* s = currentSnapshot(app);
    std::string timeText = s ? "t = " + std::to_string(s->time) : "t = -";
    std::string stepText = s ? "step " + std::to_string(app.step) + " of " + std::to_string(snapshotCount(app) - 1)
                             : "not scheduled";
    const float readW = 112;
    text(timeText, W - 24 - readW, ty - 1, 20, kText, Face::Bold);
    text(stepText, W - 24 - readW, ty + 22, 13, kMuted);
    drawSlider(app, bx + 10, ty + 11, W - 24 - readW - 24 - bx - 10);
}

// ---- dependency graph -------------------------------------------------------------

void legendItem(float& x, float y, Color fg, Color bg, const std::string& label) {
    roundedRect(Rectangle{x, y + 2, 16, 11}, 5, bg);
    roundedOutline(Rectangle{x, y + 2, 16, 11}, 5, 1.0f, alpha(fg, 90));
    text(label, x + 21, y - 1, 13, kMuted);
    x += 21 + textWidth(label, 13) + 14;
}

void drawGraph(const App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    std::string note;
    if (r.code != 1) note = "columns follow the topological order " + std::string(dot()) + " arrow = must finish first";
    float top = cardHeader(area, "Dependency graph", "Graph + Stack DFS", note);
    if (r.code == 1) {
        Rectangle banner{area.x + 16, top + 6, area.width - 32, 64};
        roundedRect(banner, kRadiusMd, kErrBg);
        text("Input error", banner.x + 14, banner.y + 10, 14, kErr, Face::Semibold);
        text(fit(r.error, banner.width - 28, 13), banner.x + 14, banner.y + 32, 13, kText);
        return;
    }
    const Snapshot* snap = currentSnapshot(app);
    const Event* latest = latestEvent(app);
    const bool cyclic = r.code == 2;
    const std::size_t n = r.scenario.tasks.size();

    const float legendY = area.y + area.height - 26;
    const float bannerH = cyclic ? 50.0f : 0.0f;
    const float x0 = area.x + 18, x1 = area.x + area.width - 18;
    const float y0 = top + 4, y1 = legendY - 8 - bannerH - (cyclic ? 30.0f : 0.0f);

    int maxLayer = 0;
    for (std::size_t i = 0; i < n; ++i) maxLayer = r.layer[i] > maxLayer ? r.layer[i] : maxLayer;
    const float colW = (x1 - x0) / fl(maxLayer + 1);

    // Node boxes.
    DynamicArray<Rectangle> box(n);
    for (int layer = 0; layer <= maxLayer; ++layer) {
        int count = 0;
        for (std::size_t i = 0; i < n; ++i) count += r.layer[i] == layer ? 1 : 0;
        int k = 0;
        for (std::size_t i = 0; i < n; ++i) {
            if (r.layer[i] != layer) continue;
            const Task& t = r.scenario.tasks[i];
            float w = textWidth(t.name, 14, Face::Semibold) + 26 + (t.urgent ? 10.0f : 0.0f);
            w = clampf(w, 40.0f, colW - 14);
            const float h = 28;
            float cx = x0 + colW * (fl(layer) + 0.5f);
            float cy = y0 + (y1 - y0) * (fl(k) + 0.5f) / fl(count);
            box[i] = Rectangle{std::round(cx - w / 2), std::round(cy - h / 2), w, h};
            ++k;
        }
    }

    auto inCycle = [&](int from, int to) {
        for (std::size_t i = 0; i + 1 < r.cycle.size(); ++i) {
            if (r.cycle[i] == from && r.cycle[i + 1] == to) return true;
        }
        return false;
    };

    // Edges first, so the nodes sit on top.
    for (const Edge& e : r.edges) {
        const Rectangle& a = box[uz(e.from)];
        const Rectangle& b = box[uz(e.to)];
        const bool red = cyclic && inCycle(e.from, e.to);
        Color c = red ? kErr : Color{27, 33, 64, 70};
        if (!red && snap != nullptr && contains(snap->finished, e.from)) c = Color{18, 122, 62, 150};
        const float thick = red ? 2.6f : 1.6f;
        if (r.layer[uz(e.to)] > r.layer[uz(e.from)]) {
            Vector2 p{a.x + a.width, a.y + a.height / 2}, q{b.x - 2, b.y + b.height / 2};
            DrawLineBezier(p, Vector2{q.x - 6, q.y}, thick, c);
            arrowHead(q, Vector2{q.x - 10, q.y}, red ? 10.0f : 8.0f, c);
        } else {
            // An edge back to an earlier column: the edge that closes a cycle.
            Vector2 p{a.x + a.width / 2, a.y + a.height}, q{b.x + b.width / 2, b.y + b.height + 2};
            float dip = clampf(y1 + 24 - p.y, 30.0f, 90.0f);
            DrawSplineSegmentBezierCubic(p, Vector2{p.x, p.y + dip}, Vector2{q.x, q.y + dip}, Vector2{q.x, q.y + 8},
                                         thick, c);
            arrowHead(q, Vector2{q.x, q.y + 10}, red ? 10.0f : 8.0f, c);
        }
    }

    for (std::size_t i = 0; i < n; ++i) {
        const Task& t = r.scenario.tasks[i];
        const Rectangle& b = box[i];
        const int task = static_cast<int>(i);
        Color fg = kMuted, bg = kSurface;
        float ring = 1.0f;
        Color ringColor = kLineStrong;
        if (cyclic) {
            bool member = contains(r.cycle, task);
            if (member) {
                fg = kErr;
                bg = kErrBg;
                ring = 2.0f;
                ringColor = kErr;
            }
        } else if (snap != nullptr) {
            TaskState st = stateOf(*snap, task);
            stateColors(st, fg, bg);
            ringColor = alpha(fg, 70);
            if (st == TaskState::Running) {
                Pair p = agentColors(runningAgent(*snap, task));
                fg = p.fg;
                bg = p.bg;
                ring = 2.0f;
                ringColor = p.fg;
            }
        }
        const bool highlight = latest != nullptr && latest->task == task;
        if (highlight) {
            roundedRect(Rectangle{b.x - 4, b.y - 4, b.width + 8, b.height + 8}, (b.height + 8) / 2,
                        Color{79, 70, 229, 45});
            ring = 2.0f;
            ringColor = kAccent;
        }
        roundedRect(Rectangle{b.x, b.y + 1, b.width, b.height}, b.height / 2, Color{27, 33, 64, 12});
        roundedRect(b, b.height / 2, bg);
        roundedOutline(b, b.height / 2, ring, ringColor);
        std::string name = fit(t.name, b.width - 22 - (t.urgent ? 8.0f : 0.0f), 14, Face::Semibold);
        float tw = textWidth(name, 14, Face::Semibold);
        text(name, b.x + (b.width - tw) / 2 - (t.urgent ? 4.0f : 0.0f), b.y + 6, 14, fg, Face::Semibold);
        if (t.urgent) urgentBadge(b.x + b.width - 3, b.y + 2);
    }

    if (cyclic) {
        Rectangle banner{area.x + 16, legendY - 8 - bannerH, area.width - 32, bannerH};
        roundedRect(banner, kRadiusMd, kErrBg);
        roundedOutline(banner, kRadiusMd, 1.0f, alpha(kErr, 60));
        std::string path;
        for (std::size_t i = 0; i < r.cycle.size(); ++i) {
            path += (i ? std::string(" ") + arrow() + " " : std::string()) + taskName(app, r.cycle[i]);
        }
        text("Cycle found by the Stack DFS:  " + path, banner.x + 14, banner.y + 8, 14, kErr, Face::Semibold);
        text(fit("Each task in it waits for the one before it, so none can ever start. SOARta stops here (exit code 2).",
                 banner.width - 28, 12),
             banner.x + 14, banner.y + 28, 12, kText);
    }

    // Legend.
    float lx = area.x + 20;
    if (cyclic) {
        legendItem(lx, legendY, kErr, kErrBg, "in the cycle");
        legendItem(lx, legendY, kMuted, kSurface, "blocked");
    } else {
        legendItem(lx, legendY, kMuted, kSurface, "waiting on deps");
        legendItem(lx, legendY, kInfo, kInfoBg, "ready (Queue)");
        legendItem(lx, legendY, kLead, kLeadBg, "in a line (Deque)");
        legendItem(lx, legendY, agentColors(0).fg, agentColors(0).bg, "running");
        legendItem(lx, legendY, kOk, kOkBg, "done");
    }
    urgentBadge(lx + 7, legendY + 7);
    text("urgent", lx + 19, legendY - 1, 13, kMuted);
    lx += 19 + textWidth("urgent", 13) + 14;
    if (!cyclic) {
        roundedOutline(Rectangle{lx, legendY + 1, 16, 13}, 6, 2.0f, kAccent);
        text("latest event", lx + 21, legendY - 1, 13, kMuted);
    }
}

// ---- timeline -----------------------------------------------------------------------

void drawTimeline(App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    float top = cardHeader(area, "Timeline", "DynamicArray<Event>",
                          "one row per agent " + std::string(dot()) + " faded bars are still to come");
    const Snapshot* snap = currentSnapshot(app);
    if (snap == nullptr) {
        emptyNote(area, top, r.code == 2 ? "No timeline: the dependency check failed, so the simulation never started."
                                         : "No timeline: the scenario could not be read.");
        return;
    }
    const std::size_t nAgents = r.scenario.agents.size();
    const float labelW = 116;
    const float x0 = area.x + 18 + labelW, x1 = area.x + area.width - 26;
    const float axisH = 22;
    const float rowsTop = top + 2, rowsBottom = area.y + area.height - 12 - axisH;
    const float rowH = std::fmin(44.0f, (rowsBottom - rowsTop) / fl(nAgents));
    const float rowsH = rowH * fl(nAgents);
    const float scale = (x1 - x0) / fl(r.makespan);

    // Grid and axis.
    const int every = r.makespan <= 30 ? 1 : (r.makespan <= 60 ? 5 : 10);
    for (int t = 0; t <= r.makespan; ++t) {
        float x = x0 + fl(t) * scale;
        DrawRectangle(ri(x), ri(rowsTop), 1, ri(rowsH), kLine);
        if (t % every == 0 || t == r.makespan) {
            std::string label = std::to_string(t);
            text(label, x - textWidth(label, 12) / 2, rowsTop + rowsH + 5, 12, kMuted);
        }
    }

    for (std::size_t a = 0; a < nAgents; ++a) {
        float y = rowsTop + fl(a) * rowH;
        if (a > 0) DrawRectangle(ri(area.x + 18), ri(y), ri(x1 - area.x - 18), 1, kLine);
        float av = std::fmin(26.0f, rowH - 10);
        avatar(area.x + 18, y + (rowH - av) / 2, av, static_cast<int>(a), r.scenario.agents[a]);
        text(fit(r.scenario.agents[a], labelW - av - 18, 14, Face::Semibold), area.x + 18 + av + 9,
             y + (rowH - 14) / 2 - 1, 14, kText, Face::Semibold);
    }

    const float now = fl(snap->time);
    for (std::size_t t = 0; t < app.runs.size(); ++t) {
        const TaskRun& run = app.runs[t];
        if (run.startEvent < 0) continue;
        const Task& task = r.scenario.tasks[t];
        Pair c = agentColors(run.agent);
        float y = rowsTop + fl(run.agent) * rowH;
        Rectangle bar{x0 + fl(run.start) * scale + 1, y + 6, fl(run.end - run.start) * scale - 2, rowH - 12};
        const bool started = static_cast<std::size_t>(run.startEvent) < snap->eventCount;
        const bool done = contains(snap->finished, static_cast<int>(t));
        if (!started) {
            roundedRect(bar, 8, alpha(c.bg, 120));
            roundedOutline(bar, 8, 1.0f, alpha(c.fg, 35));
        } else {
            roundedRect(bar, 8, c.bg);
            roundedOutline(bar, 8, done ? 1.0f : 2.0f, alpha(c.fg, done ? 90 : 255));
            if (!done && now < fl(run.end)) {
                // The part of a running task that has not happened yet.
                float cut = x0 + now * scale;
                Rectangle rest{cut, bar.y + 2, bar.x + bar.width - cut - 2, bar.height - 4};
                if (rest.width > 2) roundedRect(rest, 6, Color{255, 255, 255, 140});
            }
        }
        if (task.urgent) {
            DrawRectangle(ri(bar.x + 4), ri(bar.y + 4), 3, ri(bar.height - 8), started ? kErr : alpha(kErr, 110));
        }
        std::string label = fit(task.name + (task.urgent ? " !" : ""), bar.width - 16, 13, Face::Semibold);
        if (bar.width > 24) {
            text(label, bar.x + (task.urgent ? 11.0f : 8.0f), bar.y + (bar.height - 13) / 2 - 1, 13,
                 started ? c.fg : alpha(c.fg, 120), Face::Semibold);
        }
    }

    // "Now" line.
    float nx = x0 + now * scale;
    DrawRectangle(ri(nx - 1), ri(rowsTop - 4), 2, ri(rowsH + 8), kAccent);
    std::string nowLabel = "t=" + std::to_string(snap->time);
    float nw = pill(0, 0, nowLabel, 11, kSurface, kAccent, Face::Semibold, false);
    pill(clampf(nx - nw / 2, x0 - 10, x1 + 10 - nw), rowsTop + rowsH + 2, nowLabel, 11, kSurface, kAccent);

    // Click on the chart to jump to that time.
    Rectangle hit{x0 - 6, rowsTop, x1 - x0 + 12, rowsH};
    if (CheckCollisionPointRec(GetMousePosition(), hit)) {
        wantHand();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            int t = static_cast<int>(std::lround((GetMousePosition().x - x0) / scale));
            t = t < 0 ? 0 : (t > r.makespan ? r.makespan : t);
            app.step = stepAtTime(app, t);
            app.playing = false;
        }
    }
}

// ---- ready queue ----------------------------------------------------------------------

void drawQueue(const App& app, Rectangle area) {
    card(area);
    float top = cardHeader(area, "Ready queue", "Queue");
    const Snapshot* snap = currentSnapshot(app);
    const float captionH = 40;
    if (snap == nullptr) {
        emptyNote(area, top, "Nothing is ready: scheduling never started.");
        return;
    }
    const Event* latest = latestEvent(app);
    float x = area.x + 20, y = top + 10;
    const float right = area.x + area.width - 20;
    const float h = pillHeight(13);
    if (snap->ready.empty()) {
        roundedOutline(Rectangle{x, y, 74, h}, h / 2, 1.0f, kLineStrong);
        text("empty", x + 18, y + 3, 13, kMuted);
    } else {
        text("front", x, y - 1, 12, kMuted, Face::Semibold);
        y += 14;
        for (std::size_t i = 0; i < snap->ready.size(); ++i) {
            int task = snap->ready[i];
            float w = taskChip(app, 0, 0, task, kInfo, kInfoBg, false, false);
            if (x + w > right && x > area.x + 20) {
                x = area.x + 20;
                y += h + 8;
            }
            bool hl = latest != nullptr && latest->kind == EventKind::Done && contains(latest->released, task);
            taskChip(app, x, y, task, kInfo, kInfoBg, hl);
            x += w + 8;
            if (i + 1 == snap->ready.size()) text("back", x - w - 8 + w - textWidth("back", 12, Face::Semibold), y + h + 2,
                                                  12, kMuted, Face::Semibold);
        }
    }
    wrapped("Tasks whose dependencies are all done wait here. ASSIGN dequeues from the front (first in, first out).",
            area.x + 20, area.y + area.height - captionH - 6, area.width - 40, 13, kMuted, Face::Regular, 3, 3);
}

// ---- round robin ring -------------------------------------------------------------------

void drawRing(const App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    float top = cardHeader(area, "Round robin", "CircularLinkedList");
    const Snapshot* snap = currentSnapshot(app);
    if (snap == nullptr) {
        emptyNote(area, top, "No turns taken: scheduling never started.");
        return;
    }
    const std::size_t n = r.scenario.agents.size();
    const float captionH = 34;
    const float bottom = area.y + area.height - captionH - 10;
    Vector2 c{area.x + area.width / 2, (top + bottom) / 2 + 4};
    float R = std::fmin(area.width * 0.30f, (bottom - top) * 0.36f);
    DrawRing(c, R - 1.0f, R + 1.0f, 0, 360, 72, kLineStrong);
    const float pi = 3.14159265f;
    auto angleOf = [&](std::size_t i) { return pi + 2 * pi * fl(i) / fl(n); };
    // Arrowheads between neighbours show the direction of next().
    for (std::size_t i = 0; i < n; ++i) {
        float a0 = angleOf(i), a1 = angleOf(i) + 2 * pi / fl(n);
        float mid = (a0 + a1) / 2;
        Vector2 tip{c.x + std::cos(mid + 0.06f) * R, c.y + std::sin(mid + 0.06f) * R};
        Vector2 from{c.x + std::cos(mid - 0.12f) * R, c.y + std::sin(mid - 0.12f) * R};
        arrowHead(tip, from, 9, kMuted);
    }
    for (std::size_t i = 0; i < n; ++i) {
        float a = angleOf(i);
        Vector2 p{c.x + std::cos(a) * R, c.y + std::sin(a) * R};
        const bool next = snap->nextAgent == static_cast<int>(i);
        const float size = 34;
        if (next) {
            DrawCircleV(p, size / 2 + 8, Color{79, 70, 229, 40});
            roundedOutline(Rectangle{p.x - size / 2 - 3, p.y - size / 2 - 3, size + 6, size + 6}, (size + 6) * 0.36f,
                           2.0f, kAccent);
        }
        avatar(p.x - size / 2, p.y - size / 2, size, static_cast<int>(i), r.scenario.agents[i]);
        const std::string& name = r.scenario.agents[i];
        text(name, p.x - textWidth(name, 12, Face::Semibold) / 2, p.y + size / 2 + 4, 12, kText, Face::Semibold);
        if (next) {
            float w = pill(0, 0, "next", 12, kSurface, kAccent, Face::Semibold, false);
            pill(p.x - w / 2, p.y - size / 2 - 26, "next", 12, kSurface, kAccent);
        }
    }
    std::string who = r.scenario.agents[uz(snap->nextAgent)];
    wrapped("The cursor marks whose turn is next. The next ready task goes to " + who + ", then the cursor moves on.",
            area.x + 18, area.y + area.height - captionH - 6, area.width - 36, 13, kMuted, Face::Regular, 3, 3);
}

// ---- hash table -------------------------------------------------------------------------

void drawHash(const App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    float top = cardHeader(area, "Task registry", "HashTable");
    const HashTableInfo& h = r.taskTable;
    if (h.buckets == 0) {
        emptyNote(area, top, "The registry was not built because the scenario could not be read.");
        return;
    }
    const float x = area.x + 20, w = area.width - 40;
    char load[16];
    std::snprintf(load, sizeof load, "%.2f", static_cast<double>(h.entries) / static_cast<double>(h.buckets));
    std::string facts = std::to_string(h.entries) + " names in " + std::to_string(h.buckets) + " buckets " + dot() +
                        " load " + load + " " + dot() + " longest chain " + std::to_string(h.longestChain);
    text(fit(facts, w, 13), x, top + 4, 13, kMuted);

    // One cell per bucket; filled cells hold a chain.
    float y = top + 24;
    const float cell = std::fmin(20.0f, w / fl(h.buckets));
    for (std::size_t b = 0; b < h.buckets; ++b) {
        int count = 0;
        for (int bucket : h.bucketOf) count += uz(bucket) == b ? 1 : 0;
        Rectangle rc{x + fl(b) * cell, y, cell - 2, 18};
        roundedRect(rc, 4, count > 0 ? kLeadBg : kSurface2);
        if (count > 0) {
            std::string cnt = std::to_string(count);
            text(cnt, rc.x + (rc.width - textWidth(cnt, 11, Face::Semibold)) / 2, rc.y + 2, 11, kLead,
                 Face::Semibold);
        }
    }
    y += 26;

    // The chains themselves. New entries go to the head of a chain, so the
    // last task inserted is listed first.
    const float colW = w / 2;
    const float rowH = 18;
    const float maxY = area.y + area.height - 12 - rowH;
    int shown = 0;
    for (std::size_t b = 0; b < h.buckets; ++b) {
        std::string chain;
        for (std::size_t i = h.bucketOf.size(); i > 0; --i) {
            if (uz(h.bucketOf[i - 1]) != b) continue;
            chain += (chain.empty() ? "" : std::string(" ") + arrow() + " ") + r.scenario.tasks[i - 1].name;
        }
        if (chain.empty()) continue;
        float cx = x + fl(shown % 2) * colW;
        float cy = y + fl(shown / 2) * rowH;
        if (cy > maxY) break;
        std::string label = "[" + std::to_string(b) + "]";
        text(label, cx, cy, 13, kLead, Face::Mono);
        text(fit(chain, colW - 40, 13, Face::Mono), cx + 36, cy, 13, kText, Face::Mono);
        ++shown;
    }
}

// ---- agent lines (Deques) ----------------------------------------------------------------

void drawLines(const App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    float top = cardHeader(area, "Agent lines", "Deque per agent");
    const Snapshot* snap = currentSnapshot(app);
    if (snap == nullptr) {
        emptyNote(area, top, r.code == 2 ? "No task was assigned: SOARta refuses to schedule a graph with a cycle."
                                         : "No agents to show.");
        return;
    }
    const Event* latest = latestEvent(app);
    const std::size_t n = r.scenario.agents.size();
    const float captionH = 22;
    const float rowH = std::fmin(86.0f, (area.y + area.height - captionH - 12 - top) / fl(n));
    const float x = area.x + 18, right = area.x + area.width - 18;
    for (std::size_t a = 0; a < n; ++a) {
        const AgentView& view = snap->agents[a];
        const int agent = static_cast<int>(a);
        float y = top + 4 + fl(a) * rowH;
        if (a > 0) DrawRectangle(ri(x), ri(y - 5), ri(right - x), 1, kLine);
        avatar(x, y, 26, agent, r.scenario.agents[a]);
        text(r.scenario.agents[a], x + 34, y + 4, 15, kText, Face::Semibold);
        float nx = x + 34 + textWidth(r.scenario.agents[a], 15, Face::Semibold) + 10;
        if (snap->nextAgent == agent) pill(nx, y + 3, "next turn", 12, kSurface, kAccent);

        // Right side: what the agent is doing now.
        std::string status;
        Pair c = agentColors(agent);
        if (view.current >= 0) {
            status = "running " + taskName(app, view.current) + " until t=" + std::to_string(view.finishAt);
            float w = pill(0, 0, status, 12, c.fg, c.bg, Face::Semibold, false);
            pill(right - w, y + 3, status, 12, c.fg, c.bg);
        } else {
            float w = pill(0, 0, "idle", 12, kMuted, kSurface2, Face::Semibold, false);
            pill(right - w, y + 3, "idle", 12, kMuted, kSurface2);
        }

        // The Deque, front first.
        float lx = x + 34, ly = y + 31;
        text("front", lx, ly + 4, 12, kMuted, Face::Semibold);
        lx += textWidth("front", 12, Face::Semibold) + 8;
        if (view.line.empty()) {
            text("(empty)", lx, ly + 3, 13, kMuted);
        }
        for (std::size_t i = 0; i < view.line.size(); ++i) {
            int task = view.line[i];
            const bool urgent = r.scenario.tasks[uz(task)].urgent;
            const bool hl = latest != nullptr && latest->kind == EventKind::Assign && latest->task == task;
            float w = taskChip(app, 0, 0, task, kLead, kLeadBg, hl, false);
            if (lx + w > right) {
                text("...", lx, ly + 2, 13, kMuted);
                break;
            }
            taskChip(app, lx, ly, task, urgent ? kErr : kLead, urgent ? kErrBg : kLeadBg, hl);
            lx += w + 7;
        }
        // Say how the latest task got into this line.
        if (latest != nullptr && latest->kind == EventKind::Assign && latest->agent == agent) {
            std::string how = latest->front ? "urgent: push_front, it jumped to the front" : "push_back: joined at the back";
            text(fit(how, right - x - 34, 12, Face::Semibold), x + 34, ly + pillHeight(13) + 3, 12,
                 latest->front ? kErr : kMuted, Face::Semibold);
        } else if (latest != nullptr && latest->kind == EventKind::Start && latest->agent == agent) {
            text("pop_front: " + taskName(app, latest->task) + " left the line and started", x + 34,
                 ly + pillHeight(13) + 3, 12, kMuted, Face::Semibold);
        }
    }
    text(fit("Normal tasks push_back. Urgent tasks push_front. START takes pop_front.", area.width - 36, 13), x,
         area.y + area.height - captionH - 4, 13, kMuted);
}

// ---- event log -------------------------------------------------------------------------------

void eventRow(const App& app, const Event& e, float x, float y, float width, unsigned char a) {
    std::string desc = describeEvent(app.r, e);
    std::size_t space = desc.find(' ');
    std::string kind = desc.substr(0, space);
    std::string rest = space == std::string::npos ? "" : desc.substr(space + 1);
    std::string urgentPart;
    std::size_t f = rest.find(" FRONT (urgent)");
    if (f != std::string::npos) {
        urgentPart = rest.substr(f + 1);
        rest = rest.substr(0, f);
    }
    std::string t = "t=" + std::to_string(e.time);
    text(t, x, y, 13, alpha(kMuted, a), Face::Mono);
    Color kc = e.kind == EventKind::Done ? kOk : (e.kind == EventKind::Assign ? kInfo : kLead);
    float kx = x + textWidth("t=00 ", 13, Face::Mono);
    text(kind, kx, y, 13, alpha(kc, a), Face::Mono);
    float rx = kx + textWidth("ASSIGN ", 13, Face::Mono);
    std::string shown = fit(rest, width - (rx - x) - (urgentPart.empty() ? 0.0f : textWidth(urgentPart, 13, Face::Mono) + 8),
                            13, Face::Mono);
    text(shown, rx, y, 13, alpha(kText, a), Face::Mono);
    if (!urgentPart.empty()) {
        text(urgentPart, rx + textWidth(shown + " ", 13, Face::Mono), y, 13, alpha(kErr, a), Face::Mono);
    }
}

void drawLog(const App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    const Snapshot* snap = currentSnapshot(app);
    std::string tag = snap ? std::to_string(snap->eventCount) + " of " + std::to_string(r.events.size()) + " events" : "";
    float top = cardHeader(area, "Event log", tag);
    const float x = area.x + 18, w = area.width - 36;
    const float lineH = 22;
    if (snap == nullptr) {
        // What the workflow did before it stopped, from the result itself.
        float y = top + 6;
        if (r.code == 2) {
            std::string path;
            for (std::size_t i = 0; i < r.cycle.size(); ++i) path += (i ? " -> " : "") + taskName(app, r.cycle[i]);
            text("parse     " + std::to_string(r.scenario.tasks.size()) + " tasks, " +
                     std::to_string(r.scenario.agents.size()) + " agents",
                 x, y, 13, kText, Face::Mono);
            text("HashTable names resolved, " + std::to_string(r.edges.size()) + " edges", x, y + lineH, 13, kText,
                 Face::Mono);
            text("Stack DFS " + path, x, y + 2 * lineH, 13, kErr, Face::Mono);
            text("stop      exit code 2, nothing scheduled", x, y + 3 * lineH, 13, kErr, Face::Mono);
        } else {
            wrapped("error: " + r.error, x, y, w, 13, kErr, Face::Mono);
        }
        return;
    }
    const float bottom = area.y + area.height - 12;
    int capacity = static_cast<int>((bottom - top - 4) / lineH);
    const bool hasNext = snap->eventCount < r.events.size();
    int pastRows = capacity - (hasNext ? 1 : 0);
    if (pastRows < 1) pastRows = 1;
    std::size_t count = snap->eventCount;
    std::size_t first = count > static_cast<std::size_t>(pastRows) ? count - static_cast<std::size_t>(pastRows) : 0;
    float y = top + 4;
    if (count == 0) {
        text("t=0  start: " + std::to_string(snap->ready.size()) + " tasks in the ready queue", x, y + 3, 13, kMuted,
             Face::Mono);
        y += lineH;
    }
    for (std::size_t i = first; i < count; ++i) {
        if (i + 1 == count) roundedRect(Rectangle{x - 8, y - 1, w + 16, lineH}, 8, kLeadBg);
        eventRow(app, r.events[i], x, y + 3, w, 255);
        y += lineH;
    }
    if (hasNext) {
        text("next", x - 2, y + 4, 11, kMuted, Face::Semibold);
        eventRow(app, r.events[count], x + 30, y + 3, w - 30, 110);
    }
}

// ---- summary ----------------------------------------------------------------------------------

void drawSummary(const App& app, Rectangle area) {
    const WorkflowResult& r = app.r;
    card(area);
    float top = cardHeader(area, "Summary", r.code == 0 ? "whole run" : "");
    const float x = area.x + 18, w = area.width - 36;
    if (r.code != 0) {
        Rectangle banner{x, top + 6, w, 70};
        roundedRect(banner, kRadiusMd, kErrBg);
        text(r.code == 2 ? "Dependency check: FAILED" : "Input error", banner.x + 14, banner.y + 10, 15, kErr,
             Face::Semibold);
        wrapped(r.code == 2 ? "Exit code 2. A graph with a cycle has no valid order, so Kahn's algorithm and the "
                              "simulation are skipped."
                            : r.error,
                banner.x + 14, banner.y + 32, banner.width - 28, 12, kText, Face::Regular, 3, 2);
        return;
    }
    // Big numbers.
    float y = top + 4;
    text(std::to_string(r.makespan), x, y - 4, 30, kText, Face::Bold);
    float mw = textWidth(std::to_string(r.makespan), 30, Face::Bold);
    text("time units", x + mw + 8, y + 2, 12, kMuted);
    text("makespan", x + mw + 8, y + 17, 12, kMuted, Face::Semibold);
    std::string done = std::to_string(r.completionOrder.size()) + "/" + std::to_string(r.scenario.tasks.size());
    float dx = x + w * 0.5f;
    text(done, dx, y - 4, 30, kText, Face::Bold);
    float dw = textWidth(done, 30, Face::Bold);
    text("tasks", dx + dw + 8, y + 2, 12, kMuted);
    text("completed", dx + dw + 8, y + 17, 12, kMuted, Face::Semibold);
    y += 42;

    // Busy time per agent, as SOAR-style meters.
    for (std::size_t a = 0; a < r.finalAgents.size(); ++a) {
        const AgentView& v = r.finalAgents[a];
        avatar(x, y, 20, static_cast<int>(a), r.scenario.agents[a]);
        text(fit(r.scenario.agents[a], 70, 13, Face::Semibold), x + 28, y + 2, 13, kText, Face::Semibold);
        std::string figure = std::to_string(v.busyTime) + " busy " + dot() + " " +
                             std::to_string(v.busyTime * 100 / r.makespan) + "%";
        float fw = textWidth(figure, 13);
        float tx = x + 104, tw = w - 104 - fw - 12;
        roundedRect(Rectangle{tx, y + 7, tw, 7}, 3.5f, kTrack);
        float fill = tw * fl(v.busyTime) / fl(r.makespan);
        if (fill > 4) {
            DrawRectangleGradientH(ri(tx + 3), ri(y + 7), ri(fill - 6), 7, Color{95, 85, 230, 255}, Color{109, 92, 232, 255});
            DrawCircleV(Vector2{tx + 3.5f, y + 10.5f}, 3.5f, Color{95, 85, 230, 255});
            DrawCircleV(Vector2{tx + fill - 3.5f, y + 10.5f}, 3.5f, Color{109, 92, 232, 255});
        }
        text(figure, x + w - fw, y + 2, 13, kMuted);
        y += 25;
    }
    y += 2;

    auto orderLine = [&](const std::string& title, const DynamicArray<int>& tasks) {
        text(title, x, y, 13, kMuted, Face::Semibold);
        y += 17;
        std::string s;
        for (std::size_t i = 0; i < tasks.size(); ++i) {
            s += (i ? std::string(" ") + arrow() + " " : std::string()) + taskName(app, tasks[i]);
        }
        float room = area.y + area.height - 12 - y;
        int lines = room > 36 ? 2 : 1;
        y += wrapped(s, x, y, w, 13, kText, Face::Regular, 3, lines) + 4;
    };
    orderLine("Valid order (Kahn's algorithm, Queue)", r.order);
    if (y < area.y + area.height - 36) orderLine("Completion order", r.completionOrder);
}

// ---- command line ------------------------------------------------------------------------------

struct Options {
    std::string scenario = "urgent";
    long long step = -1;
    int time = -1;
    std::string screenshot;
    int width = 1280;
    int height = 800;
    bool sizeGiven = false;
};

bool parseOptions(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&](std::string& out) {
            if (i + 1 >= argc) return false;
            out = argv[++i];
            return true;
        };
        std::string v;
        if (a == "--scenario" && value(v)) {
            o.scenario = v;
        } else if (a == "--step" && value(v)) {
            o.step = std::atoll(v.c_str());
        } else if (a == "--time" && value(v)) {
            o.time = std::atoi(v.c_str());
        } else if (a == "--screenshot" && value(v)) {
            o.screenshot = v;
        } else if (a == "--size" && value(v)) {
            int w = 0, h = 0;
            if (std::sscanf(v.c_str(), "%dx%d", &w, &h) != 2 || w < 400 || h < 300) return false;
            o.width = w;
            o.height = h;
            o.sizeGiven = true;
        } else {
            return false;
        }
    }
    return true;
}

void drawFrame(App& app) {
    const float W = fl(GetScreenWidth()), H = fl(GetScreenHeight());
    beginFrame();
    backdrop(GetScreenWidth(), GetScreenHeight());
    Layout L = computeLayout(W, H);
    drawGraph(app, L.graph);
    drawTimeline(app, L.timeline);
    drawQueue(app, L.queue);
    drawRing(app, L.ring);
    drawHash(app, L.hash);
    drawLines(app, L.lines);
    drawLog(app, L.log);
    drawSummary(app, L.summary);
    drawHeader(app, W);  // last, so its soft shadow falls on the cards
    endFrame();
}

void handleKeys(App& app) {
    const long long step = static_cast<long long>(app.step);
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) {
        setStep(app, step + 1);
        app.playing = false;
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) {
        setStep(app, step - 1);
        app.playing = false;
    }
    if (IsKeyPressed(KEY_HOME)) setStep(app, 0);
    if (IsKeyPressed(KEY_END)) setStep(app, static_cast<long long>(snapshotCount(app)));
    if (IsKeyPressed(KEY_SPACE) && snapshotCount(app) > 1) {
        if (!app.playing && app.step + 1 >= snapshotCount(app)) app.step = 0;
        app.playing = !app.playing;
        app.playClock = 0.0f;
    }
    if (IsKeyPressed(KEY_ONE)) loadScenario(app, 0);
    if (IsKeyPressed(KEY_TWO)) loadScenario(app, 1);
    if (IsKeyPressed(KEY_THREE)) loadScenario(app, 2);
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    if (!parseOptions(argc, argv, opt)) {
        std::fprintf(stderr,
                     "usage: soarta_gui [--scenario basic|urgent|cycle|<file>] [--step N | --time T]\n"
                     "                  [--screenshot out.png] [--size 1280x800]\n");
        return 1;
    }
    const bool shot = !opt.screenshot.empty();

    SetTraceLogLevel(LOG_ERROR);  // raylib prints only real errors
    SetConfigFlags(shot ? FLAG_WINDOW_HIDDEN : (FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT));
    InitWindow(opt.width, opt.height, "SOARta - data structures demo");
    if (!shot) {
        // Keep the window on smaller screens (for example a 1366x768 laptop).
        const int monitor = GetCurrentMonitor();
        const int mw = GetMonitorWidth(monitor), mh = GetMonitorHeight(monitor);
        if (!opt.sizeGiven && mw > 0 && mh > 0 && (mw < opt.width + 40 || mh < opt.height + 80)) {
            int w = mw - 40 < opt.width ? mw - 40 : opt.width;
            int h = mh - 80 < opt.height ? mh - 80 : opt.height;
            SetWindowSize(w, h);
            SetWindowPosition((mw - w) / 2, (mh - h) / 2);
        }
        SetWindowMinSize(1000, 640);
        SetTargetFPS(60);
    }
    loadFonts();

    App app;
    app.scenarioDir = findScenarioDir();
    int tab = -1;
    for (int i = 0; i < kScenarioCount; ++i) {
        if (opt.scenario == kScenarios[i].key) tab = i;
    }
    if (tab >= 0) loadScenario(app, tab);
    else loadFile(app, opt.scenario, opt.scenario, -1);
    if (opt.step >= 0) setStep(app, opt.step);
    else if (opt.time >= 0) app.step = stepAtTime(app, opt.time);

    if (shot) {
        // Draw the chosen moment once and save it.
        for (int frame = 0; frame < 2; ++frame) {
            BeginDrawing();
            drawFrame(app);
            EndDrawing();
        }
        Image image = LoadImageFromScreen();
        bool ok = ExportImage(image, opt.screenshot.c_str());
        UnloadImage(image);
        unloadFonts();
        CloseWindow();
        std::printf("%s %s\n", ok ? "saved" : "could not save", opt.screenshot.c_str());
        return ok ? 0 : 1;
    }

    while (!WindowShouldClose()) {
        handleKeys(app);
        if (app.playing) {
            app.playClock += GetFrameTime();
            if (app.playClock >= kPlaySeconds) {
                app.playClock = 0.0f;
                if (app.step + 1 < snapshotCount(app)) ++app.step;
                else app.playing = false;
            }
        }
        BeginDrawing();
        drawFrame(app);
        EndDrawing();
    }
    unloadFonts();
    CloseWindow();
    return 0;
}
