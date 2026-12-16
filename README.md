# SOARta: a deterministic multi-agent task scheduler simulator

CS 210 (Data Structures) final project, **checkpoint version**.

## Problem statement

Several agents (workers) have to complete a set of tasks. Some tasks depend on
others, some are urgent, and each one takes a known amount of time. SOARta reads
a plain-text scenario that lists agents and tasks, then:

1. checks the dependency graph and rejects it if there is a cycle, naming the cycle;
2. computes a valid order (Kahn's topological sort);
3. hands ready tasks to agents in round-robin order, letting urgent tasks jump to
   the front of an agent's line;
4. simulates time and prints a timeline and a summary.

The same input always produces the same output. SOARta is a simplified model of the
scheduler idea in the author's personal project "SOAR".

## Build and run

You need CMake 3.16 or newer and a C++17 compiler (g++, clang++ or MSVC).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/soarta_tests                   # unit + end-to-end tests
./build/soarta scenarios/basic.txt     # run a scenario
```

On Windows with MinGW, add `-G "MinGW Makefiles"` to the first command and run
`build\soarta.exe scenarios\basic.txt`.

Without CMake, plain g++ works too (run from the project folder):

```sh
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude main.cpp src/*.cpp -o soarta
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude -Itests -DSOARTA_SCENARIO_DIR='"scenarios"' \
    tests/*.cpp src/*.cpp -o soarta_tests
```

**CLion:** open the project folder (CLion reads `CMakeLists.txt`), pick the
`soarta`, `soarta_tests` or `soarta_gui` run configuration, and for `soarta` set
the program argument to `scenarios/basic.txt` with the working directory set to
the project folder.

The first time CMake runs, it downloads raylib 6.2 (a small graphics library)
for `soarta_gui`. That needs an internet connection once and takes about a
minute. To build only the program and the tests, add `-DSOARTA_BUILD_GUI=OFF`
to the first `cmake` command.

Note: on Windows PCs with Smart App Control turned on, freshly built unsigned
programs may be blocked from running. In that case, build and run under WSL with
the g++ commands above. `docs/checkpoint-evidence.md` explains this.

## Demo window (`soarta_gui`)

`soarta_gui` shows a run step by step, so you can watch the data structures
change. Its look follows the author's SOAR project: light pastel backdrop,
white rounded cards, pill tabs and buttons, indigo accent.

**Run it in CLion:** open the folder, wait for CMake to finish (the first time
it downloads raylib), pick `soarta_gui` in the run configuration list and click
Run. No program arguments are needed; the window finds `scenarios/` by itself.

What the window shows:

| Card | What it shows | Data structure |
|---|---|---|
| Dependency graph | Tasks in columns by topological order. Colour shows each task's state; a cycle is drawn in red and named | `Graph`, cycle check with `Stack` |
| Timeline | One row per agent with a bar per task. Faded bars are still to come; the blue line is the current time | `DynamicArray` of events |
| Ready queue | Tasks whose dependencies are done, front first | `Queue` |
| Round robin | The ring of agents and the cursor: whose turn is next | `CircularLinkedList` |
| Task registry | Which bucket each task name hashes to, and the chains | `HashTable` |
| Agent lines | Each agent's line, front first, and what it is running. Urgent tasks appear at the front | `Deque` per agent |
| Event log | The events so far; the newest is highlighted, the next one is shown faded | |
| Summary | Makespan, busy time per agent, Kahn's order and the completion order | |

Controls: the **Basic**, **Urgent** and **Cycle** tabs pick a scenario.
**Step** and **Back** move one event at a time, **Play** steps on its own, and
the slider jumps to any moment. Clicking the timeline jumps to that time. Keys:
Space play or pause, Left and Right step, Home and End, 1 2 3 for the scenarios.

Try this: click **Urgent**, then press **Step** ten times (to t=1). The event log
shows `ASSIGN hotfix -> alpha FRONT (urgent)` and the Agent lines card shows
`hotfix` at the front of alpha's line, ahead of `docs` and `report`. Then click
**Cycle**: the graph draws `a -> b -> c -> a` in red and nothing is scheduled.

The window does not schedule anything itself. `runWorkflow()` in
`src/Dispatcher.cpp` runs the workflow once and returns a `WorkflowResult`:
every event, a snapshot of the Queue, Deques and round-robin cursor after every
event, and the summary. The command-line program prints that result as text;
the window draws it. raylib is used only for drawing.

For repeatable pictures, `soarta_gui --scenario urgent --step 10 --screenshot out.png`
draws one moment, saves it and exits (`--time T` picks the end of time T
instead). The pictures in `docs/screenshots/` were made this way.

Text uses the Segoe UI and Consolas fonts that come with Windows. They are read
from `C:\Windows\Fonts` and are not copied into this repository. Without them
the window falls back to raylib's built-in font.

Exit codes: `0` success, `1` usage, file or input error, `2` dependency cycle.

## Scenario format

```text
# '#' starts a comment; blank lines are ignored
agent <name>
task  <name> <priority> <duration> [deps=a,b,...] [urgent] [file=<path>]
```

`duration` is a whole number of time units, 1 or more. `deps` lists the tasks that
must finish first. `urgent` sends the task to the front of its agent's line.
`file` is the path the task touches. At the checkpoint, `priority` and `file`
are only displayed. The final version will use them (priority heap, file index).

## Usage example

```text
$ soarta scenarios/urgent.txt
...
Timeline:
  t=0   ASSIGN  scan   -> alpha  back  line now [scan]
  ...
  t=1   DONE    scan   on alpha
  t=1   ASSIGN  notes  -> beta  back  line now [lint, notes]
  t=1   ASSIGN  hotfix -> alpha  FRONT (urgent)  line now [hotfix, docs, report]
  t=1   START   hotfix on alpha, ends t=3  (touches src/server.cpp)
  ...
```

See `docs/checkpoint-evidence.md` for complete real runs of all three scenarios.

## Data structures

Every course data structure is written by hand. None of them uses the standard
library containers (`std::map`, `std::list`, `std::queue` and so on).

| Structure | Status | Role in SOARta |
|---|---|---|
| `DynamicArray<T>` | implemented | Growable array. Backs the task and agent lists, graph adjacency lists, hash buckets, Stack, Queue and Deque |
| `HashTable<V>` (separate chaining, singly linked chains, resizes past load factor 0.75) | implemented | Task registry and agent registry (name to index). Rejects duplicates and resolves `deps=` names |
| `Graph` (adjacency lists) | implemented | Task dependencies. An edge `dep -> task` means dep finishes first |
| `Stack<T>` | implemented | Iterative DFS cycle detection that reports the actual cycle |
| `Queue<T>` (circular buffer) | implemented | Kahn's topological order and the simulator's ready list |
| `Deque<T>` (circular buffer) | implemented | One line per agent. Normal tasks `push_back`, urgent tasks `push_front` |
| `CircularLinkedList<T>` | implemented | Round-robin rotation of agents |
| `DoublyLinkedList` + `LRUCache` | planned for final (interface only) | Cache of recently used per-file context |
| `BinarySearchTree` | planned for final (interface only) | Context index by file path |
| `AVLTree` | planned for final (interface only) | Session history by time, with range queries |
| `RedBlackTree` | planned for final (interface only) | Ordered task-status map, for comparison with AVL |
| `MinHeap` / `MaxHeap` | planned for final (interface only) | Priority ready set, replacing the FIFO ready queue |
| `Trie` | planned for final (interface only) | Prefix lookup of file paths |
| Sorting + binary search | planned for final (interface only) | Sorted end-of-run reports and lookups |

Each header gives the structure's Big-O. The planned headers declare their
interfaces only. `src/PlannedInterfaces.cpp` includes all of them, so every build
checks that they still compile.

## Project layout

```text
CMakeLists.txt         build: targets soarta, soarta_tests and soarta_gui
main.cpp               command-line entry point
include/               one header per data structure and per component
  DynamicArray.h HashTable.h Graph.h Stack.h Queue.h Deque.h CircularLinkedList.h
  Scenario.h GraphAlgorithms.h Dispatcher.h          (components)
  LRUCache.h BinarySearchTree.h AVLTree.h RedBlackTree.h Heap.h Trie.h Sorting.h  (planned)
src/                   Scenario.cpp GraphAlgorithms.cpp Dispatcher.cpp PlannedInterfaces.cpp
tests/                 TestRunner.h (tiny test framework), test_main.cpp,
                       test_structures.cpp, test_end_to_end.cpp, test_workflow.cpp
gui/                   main.cpp (the demo window), Theme.h Theme.cpp (SOAR-style colours, fonts, widgets)
scenarios/             basic.txt urgent.txt cycle.txt
docs/                  checkpoint-evidence.md (build, test and run evidence),
                       gui-summary.pdf, screenshots/ (pictures of the demo window)
```

## AI use disclosure

This project was built with help from an AI assistant (Claude, by Anthropic), which wrote code and documentation drafts under the author's direction; the author reviewed, tested and is responsible for the submission.

<!-- Author: add your own notes on how you used AI here -->
