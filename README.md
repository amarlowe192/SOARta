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
`soarta` or `soarta_tests` run configuration, and for `soarta` set the program
argument to `scenarios/basic.txt` with the working directory set to the project
folder.

Note: on Windows PCs with Smart App Control turned on, freshly built unsigned
programs may be blocked from running. In that case, build and run under WSL with
the g++ commands above. `docs/checkpoint-evidence.md` explains this.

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
CMakeLists.txt         build: targets soarta and soarta_tests
main.cpp               command-line entry point
include/               one header per data structure and per component
  DynamicArray.h HashTable.h Graph.h Stack.h Queue.h Deque.h CircularLinkedList.h
  Scenario.h GraphAlgorithms.h Dispatcher.h          (components)
  LRUCache.h BinarySearchTree.h AVLTree.h RedBlackTree.h Heap.h Trie.h Sorting.h  (planned)
src/                   Scenario.cpp GraphAlgorithms.cpp Dispatcher.cpp PlannedInterfaces.cpp
tests/                 TestRunner.h (tiny test framework), test_main.cpp,
                       test_structures.cpp, test_end_to_end.cpp
scenarios/             basic.txt urgent.txt cycle.txt
docs/                  checkpoint-evidence.md (build, test and run evidence)
```

## AI use disclosure

This project was built with help from an AI assistant (Claude, by Anthropic), which wrote code and documentation drafts under the author's direction; the author reviewed, tested and is responsible for the submission.

<!-- Author: add your own notes on how you used AI here -->
