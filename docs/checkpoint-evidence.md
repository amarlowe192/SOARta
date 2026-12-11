# SOARta: checkpoint evidence

Everything inside the `text` blocks below was captured from real runs on the
development PC (Windows 11) on 2026-12-10, from the project folder. Each command
is printed after `$ `, its exact output follows, and `[exit code: N]` is the
command's exit status. The output was not edited.

## 1. Build on Windows with CMake + MinGW (CLion's bundled g++ 15.2 and CMake 4.3)

This is a clean build: `build/` is deleted first. Both targets compile with
`-Wall -Wextra -pedantic` (shown by the `flags.make` lines) and produce **no
warnings**. The build output contains no `warning:` lines.

```text
$ rm -rf build
[exit code: 0]
$ g++ --version | head -1
g++.exe (GCC) 15.2.0
[exit code: 0]
$ cmake --version | head -1
cmake version 4.3.1
[exit code: 0]
$ cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
-- The CXX compiler identification is GNU 15.2.0
-- Detecting CXX compiler ABI info
-- Detecting CXX compiler ABI info - done
-- Check for working CXX compiler: C:/Program Files/JetBrains/CLion 2026.2.2/bin/mingw/bin/c++.exe - skipped
-- Detecting CXX compile features
-- Detecting CXX compile features - done
-- Configuring done (1.0s)
-- Generating done (0.1s)
-- Build files have been written to: <project folder>/build   (local path shortened for privacy)
[exit code: 0]
$ cmake --build build
[  7%] Building CXX object CMakeFiles/soarta.dir/main.cpp.obj
[ 14%] Building CXX object CMakeFiles/soarta.dir/src/Scenario.cpp.obj
[ 21%] Building CXX object CMakeFiles/soarta.dir/src/GraphAlgorithms.cpp.obj
[ 28%] Building CXX object CMakeFiles/soarta.dir/src/Dispatcher.cpp.obj
[ 35%] Building CXX object CMakeFiles/soarta.dir/src/PlannedInterfaces.cpp.obj
[ 42%] Linking CXX executable soarta.exe
[ 42%] Built target soarta
[ 50%] Building CXX object CMakeFiles/soarta_tests.dir/tests/test_main.cpp.obj
[ 57%] Building CXX object CMakeFiles/soarta_tests.dir/tests/test_structures.cpp.obj
[ 64%] Building CXX object CMakeFiles/soarta_tests.dir/tests/test_end_to_end.cpp.obj
[ 71%] Building CXX object CMakeFiles/soarta_tests.dir/src/Scenario.cpp.obj
[ 78%] Building CXX object CMakeFiles/soarta_tests.dir/src/GraphAlgorithms.cpp.obj
[ 85%] Building CXX object CMakeFiles/soarta_tests.dir/src/Dispatcher.cpp.obj
[ 92%] Building CXX object CMakeFiles/soarta_tests.dir/src/PlannedInterfaces.cpp.obj
[100%] Linking CXX executable soarta_tests.exe
[100%] Built target soarta_tests
[exit code: 0]
$ grep -h CXX_FLAGS build/CMakeFiles/soarta.dir/flags.make build/CMakeFiles/soarta_tests.dir/flags.make
CXX_FLAGS = -O3 -DNDEBUG -std=c++17 -Wall -Wextra -pedantic
CXX_FLAGS = -O3 -DNDEBUG -std=c++17 -Wall -Wextra -pedantic
[exit code: 0]
$ ./build/soarta_tests.exe
bash: line 1: ./build/soarta_tests.exe: Permission denied
[exit code: 126]
```

**Caveat: running on Windows.** The last command above shows the problem. Windows
**Smart App Control** is switched on for this PC. It blocks newly built unsigned
programs like `soarta_tests.exe`. A hello-world built with the same compiler was
blocked too. The Windows Code Integrity log recorded these blocks (events 3033,
3077 and 3118). Smart App Control was left on. Instead, the same source files were
compiled with the same standard and warning flags under **WSL Ubuntu (g++ 15.2)**,
and every program run below comes from those binaries. The program uses only
standard C++17 and is deterministic, so its output does not depend on the
platform. (In section 1 the scenario directory for the tests comes from CMake.
In section 2 it is passed as `-DSOARTA_SCENARIO_DIR`, and the tests run from the
project folder.)

## 2. Build on WSL Ubuntu with g++ (same flags, no warnings)

An empty output before `[exit code: 0]` means the compiler printed nothing: no
warnings and no errors.

```text
$ g++ --version | head -1
g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0
[exit code: 0]
$ rm -rf build/wsl && mkdir -p build/wsl
[exit code: 0]
$ g++ -std=c++17 -Wall -Wextra -pedantic -O2 -Iinclude main.cpp src/*.cpp -o build/wsl/soarta
[exit code: 0]
$ g++ -std=c++17 -Wall -Wextra -pedantic -O2 -Iinclude -Itests -DSOARTA_SCENARIO_DIR='"scenarios"' tests/*.cpp src/*.cpp -o build/wsl/soarta_tests
[exit code: 0]
```

## 3. Full test runner output

```text
$ ./build/wsl/soarta_tests
[PASS] e2e_basic_exact_timeline
[PASS] e2e_urgent_task_jumps_line
[PASS] e2e_cycle_rejected_naming_the_cycle
[PASS] e2e_same_input_same_output
[PASS] e2e_self_dependency_is_a_cycle
[PASS] e2e_bad_input_exits_1_with_message
[PASS] dynamic_array_starts_empty
[PASS] dynamic_array_single_element
[PASS] dynamic_array_grows_by_doubling
[PASS] dynamic_array_push_own_element_during_resize
[PASS] dynamic_array_copy_is_deep_and_move_empties
[PASS] dynamic_array_count_constructor_and_clear
[PASS] hash_table_empty
[PASS] hash_table_insert_find_and_duplicate_keys
[PASS] hash_table_collisions_share_one_chain
[PASS] hash_table_resizes_on_load_factor
[PASS] hash_table_remove_then_reinsert
[PASS] hash_function_is_fnv1a
[PASS] graph_adjacency_lists
[PASS] stack_lifo_and_empty_errors
[PASS] queue_fifo_single_and_empty_errors
[PASS] queue_wraparound_without_growing
[PASS] queue_grows_while_wrapped_keeps_order
[PASS] deque_both_ends_and_empty_errors
[PASS] deque_push_front_wraps_to_last_slot
[PASS] deque_grows_while_wrapped
[PASS] deque_urgent_task_jumps_the_line
[PASS] circular_list_empty
[PASS] circular_list_single_node_repeats
[PASS] circular_list_round_robin_wraps
[PASS] circular_list_remove_cursor_tail_and_last
[PASS] circular_list_foreach_and_contains
[PASS] find_cycle_none_on_dag
[PASS] find_cycle_self_loop
[PASS] find_cycle_reports_actual_cycle
[PASS] find_cycle_in_later_component
[PASS] kahn_order_is_valid_and_deterministic
[PASS] iterative_dfs_handles_long_chain
[PASS] parse_scenario_fields
[PASS] parse_scenario_errors_name_the_line

40/40 tests passed (185 checks)
[exit code: 0]
```

## 4. `scenarios/basic.txt`

```text
$ cat scenarios/basic.txt
# basic.txt - a small build pipeline shared by two agents.
# task <name> <priority> <duration> [deps=a,b] [urgent] [file=path]
agent alpha
agent beta

task fetch    3 2
task docs     1 3 file=docs/guide.md
task parse    2 3 deps=fetch file=src/parser.cpp
task lint     1 1 deps=fetch
task compile  3 4 deps=parse file=src/main.cpp
task test     2 2 deps=compile,lint
task package  1 1 deps=test,docs
[exit code: 0]

$ ./build/wsl/soarta scenarios/basic.txt
SOARta (checkpoint) - scenario: scenarios/basic.txt
Agents (2, round-robin order): alpha, beta
Tasks (7):
  name     prio  dur  urgent  deps          file
  fetch    3     2    no      -             -
  docs     1     3    no      -             docs/guide.md
  parse    2     3    no      fetch         src/parser.cpp
  lint     1     1    no      fetch         -
  compile  3     4    no      parse         src/main.cpp
  test     2     2    no      compile,lint  -
  package  1     1    no      test,docs     -
Dependency check: OK, no cycles (7 tasks, 7 dependency edges)
Valid order (Kahn): fetch, docs, parse, lint, compile, test, package

Timeline:
  t=0   ASSIGN  fetch   -> alpha  back  line now [fetch]
  t=0   ASSIGN  docs    -> beta  back  line now [docs]
  t=0   START   fetch   on alpha, ends t=2
  t=0   START   docs    on beta, ends t=3  (touches docs/guide.md)
  t=2   DONE    fetch   on alpha
  t=2   ASSIGN  parse   -> alpha  back  line now [parse]
  t=2   ASSIGN  lint    -> beta  back  line now [lint]
  t=2   START   parse   on alpha, ends t=5  (touches src/parser.cpp)
  t=3   DONE    docs    on beta
  t=3   START   lint    on beta, ends t=4
  t=4   DONE    lint    on beta
  t=5   DONE    parse   on alpha
  t=5   ASSIGN  compile -> alpha  back  line now [compile]
  t=5   START   compile on alpha, ends t=9  (touches src/main.cpp)
  t=9   DONE    compile on alpha
  t=9   ASSIGN  test    -> beta  back  line now [test]
  t=9   START   test    on beta, ends t=11
  t=11  DONE    test    on beta
  t=11  ASSIGN  package -> alpha  back  line now [package]
  t=11  START   package on alpha, ends t=12
  t=12  DONE    package on alpha

Summary:
  makespan:         12 time units
  tasks completed:  7/7
  completion order: fetch, docs, lint, parse, compile, test, package
  agent    tasks  busy  utilization
  alpha    4      10    83%
  beta     3      6     50%
[exit code: 0]
```

## 5. `scenarios/urgent.txt`

`hotfix` becomes ready at t=1. Round-robin sends it to `alpha`, whose line is
already `[docs, report]`. Because `hotfix` is urgent it goes to the front
(`push_front`) and starts at t=1. Without the urgent flag it would join the back of
the line and, by the same rules, wait behind both tasks until t=6. `notes`, a normal task, joins the back of `beta`'s line.

```text
$ cat scenarios/urgent.txt
# urgent.txt - an urgent hotfix jumps to the front of an agent's line.
# 'scan' finishes at t=1 and unlocks 'notes' (normal) and 'hotfix' (urgent).
agent alpha
agent beta

task scan    3 1
task build   2 4
task docs    1 3
task lint    1 3
task report  1 2
task notes   1 1 deps=scan
task hotfix  5 2 deps=scan urgent file=src/server.cpp
[exit code: 0]

$ ./build/wsl/soarta scenarios/urgent.txt
SOARta (checkpoint) - scenario: scenarios/urgent.txt
Agents (2, round-robin order): alpha, beta
Tasks (7):
  name    prio  dur  urgent  deps  file
  scan    3     1    no      -     -
  build   2     4    no      -     -
  docs    1     3    no      -     -
  lint    1     3    no      -     -
  report  1     2    no      -     -
  notes   1     1    no      scan  -
  hotfix  5     2    yes     scan  src/server.cpp
Dependency check: OK, no cycles (7 tasks, 2 dependency edges)
Valid order (Kahn): scan, build, docs, lint, report, notes, hotfix

Timeline:
  t=0   ASSIGN  scan   -> alpha  back  line now [scan]
  t=0   ASSIGN  build  -> beta  back  line now [build]
  t=0   ASSIGN  docs   -> alpha  back  line now [scan, docs]
  t=0   ASSIGN  lint   -> beta  back  line now [build, lint]
  t=0   ASSIGN  report -> alpha  back  line now [scan, docs, report]
  t=0   START   scan   on alpha, ends t=1
  t=0   START   build  on beta, ends t=4
  t=1   DONE    scan   on alpha
  t=1   ASSIGN  notes  -> beta  back  line now [lint, notes]
  t=1   ASSIGN  hotfix -> alpha  FRONT (urgent)  line now [hotfix, docs, report]
  t=1   START   hotfix on alpha, ends t=3  (touches src/server.cpp)
  t=3   DONE    hotfix on alpha
  t=3   START   docs   on alpha, ends t=6
  t=4   DONE    build  on beta
  t=4   START   lint   on beta, ends t=7
  t=6   DONE    docs   on alpha
  t=6   START   report on alpha, ends t=8
  t=7   DONE    lint   on beta
  t=7   START   notes  on beta, ends t=8
  t=8   DONE    report on alpha
  t=8   DONE    notes  on beta

Summary:
  makespan:         8 time units
  tasks completed:  7/7
  completion order: scan, hotfix, build, docs, lint, report, notes
  agent   tasks  busy  utilization
  alpha   4      8     100%
  beta    3      8     100%
[exit code: 0]
```

## 6. `scenarios/cycle.txt` (rejected, exit code 2)

The error names the actual cycle. `setup` and `final` touch the cycle but are not
part of it, so they are left out.

```text
$ cat scenarios/cycle.txt
# cycle.txt - must be rejected: a needs c, c needs b, b needs a.
agent alpha
agent beta

task setup  1 1
task a      1 2 deps=setup,c
task b      1 2 deps=a
task c      1 2 deps=b
task final  1 1 deps=c
[exit code: 0]

$ ./build/wsl/soarta scenarios/cycle.txt
SOARta (checkpoint) - scenario: scenarios/cycle.txt
Agents (2, round-robin order): alpha, beta
Tasks (5):
  name   prio  dur  urgent  deps     file
  setup  1     1    no      -        -
  a      1     2    no      setup,c  -
  b      1     2    no      a        -
  c      1     2    no      b        -
  final  1     1    no      c        -
Dependency check: FAILED
error: dependency cycle detected: a -> b -> c -> a (each task must finish before the next, so none can start)
[exit code: 2]
```

## 7. Complexity of each implemented operation

n = number of elements. V = tasks (vertices). E = dependency edges. A = agents.
"Amortized" means averaged over a long run of operations.

| Structure | Operation | Time | Space | Justification |
|---|---|---|---|---|
| DynamicArray | `push_back` | O(1) amortized, O(n) worst | O(n) total | Doubling means n pushes copy fewer than 2n elements in all |
| DynamicArray | `pop_back`, `operator[]`, `at`, `back` | O(1) | O(1) | Direct index into one contiguous block |
| DynamicArray | copy / `clear` | O(n) | O(n) / O(1) | Touches every element once |
| DynamicArray | move / `swap` | O(1) | O(1) | Only swaps the pointer, size and capacity |
| HashTable | `insert`, `find`, `contains`, `remove` | O(1) average, O(n) worst | O(n + buckets) | Load factor stays at most 0.75, so chains are short on average. If every key collides, there is one chain of n |
| HashTable | rehash (inside `insert`) | O(n + buckets) | O(buckets) | Each node is relinked once. Doubling keeps `insert` O(1) amortized |
| Graph | `addVertex`, `addEdge` | O(1) amortized | O(V + E) | Appends to DynamicArrays |
| Graph | `neighbors` | O(1) | O(1) | Returns a reference to the stored list |
| Graph | `hasEdge` | O(out-degree) | O(1) | Scans one adjacency list |
| Graph | `inDegrees` | O(V + E) | O(V) | Visits every list entry once |
| Stack | `push` | O(1) amortized | O(n) | DynamicArray `push_back` |
| Stack | `pop`, `top` | O(1) | O(1) | Works at the array's end |
| Queue (circular) | `enqueue` | O(1) amortized, O(n) when growing | O(n) | Writes at `(head + count) % capacity`. Doubles when full |
| Queue (circular) | `dequeue`, `front` | O(1) | O(1) | Advances `head` instead of shifting elements |
| Deque (circular) | `push_front`, `push_back` | O(1) amortized | O(n) | Moves `head` back by one (wrapping), or writes after the last element |
| Deque (circular) | `pop_front`, `pop_back`, `front`, `back`, `[i]` | O(1) | O(1) | Index arithmetic mod capacity |
| CircularLinkedList | `push_back`, `next`, `peek` | O(1) | O(1) per node | Tail pointer gives the head. The cursor moves one link |
| CircularLinkedList | `remove`, `contains`, `forEach` | O(n) | O(1) | Must walk the ring to find a node and its predecessor |
| Algorithm | `findCycle` (iterative DFS) | O(V + E) | O(V) | Each vertex is pushed once and each edge examined once. Rebuilding the cycle is O(V) |
| Algorithm | `kahnOrder` | O(V + E) | O(V) | Each vertex is enqueued once. Each edge decrements one in-degree |
| Workflow | parse + registries + graph | O(L + V + E) average | O(V + E + A) | L = characters in the file. Each name lookup is an average O(1) hash lookup |
| Workflow | simulation | O(T * A + V + E + M) | O(V + A) | T = distinct event times (at most V + 1). Each time step scans the A agents. M = total characters in the "line now" printouts |

## 8. Design decisions

- **DynamicArray as the base.** One well-tested growable array backs the Stack,
  the Queue and Deque slots, the graph's adjacency lists and the hash buckets. That
  removes duplicated memory-management code, and the cache-friendly contiguous
  storage beats node-per-element structures for these access patterns.
- **HashTable with separate chaining** instead of a BST or a sorted array. The
  registry only needs exact-name lookup and duplicate detection, so an average
  O(1) lookup beats O(log n). Chaining (rather than open addressing) keeps removal
  simple and degrades gracefully when keys collide. Resizing at load factor 0.75
  keeps chains short.
- **Adjacency lists** instead of an adjacency matrix. Dependency graphs are
  sparse, so lists use O(V + E) memory where a matrix uses O(V^2), and visiting
  a task's dependents costs only its out-degree.
- **Explicit Stack for DFS** instead of recursion. It cannot overflow the call
  stack on long dependency chains (a test checks a 100,000-task chain). The
  WHITE/GRAY/BLACK colors plus parent links recover the exact cycle to report.
- **Kahn's algorithm with a Queue** instead of reverse DFS post-order. It
  produces the order directly, detects cycles as a by-product (fewer than V
  vertices output), and matches how the simulator releases tasks as their
  dependencies finish. Breaking ties FIFO by file order keeps it deterministic.
- **Circular buffers for Queue and Deque** instead of a linked list or a shifting
  array. Both ends cost O(1) with no per-element allocation. A plain array would
  pay O(n) per dequeue.
- **Deque per agent.** One structure covers both normal arrivals (`push_back`)
  and urgent arrivals (`push_front`), and the agent always takes `pop_front`. A
  priority queue would be heavier than this checkpoint needs. Full priority
  ordering is planned for the final version with a heap.
- **CircularLinkedList for round-robin** instead of an index with `% A`. The ring
  models "whose turn is next" directly. Removing an agent (planned for the final
  version, for agents that go offline) keeps the rotation fair with no index
  fix-up.
- **Determinism.** No randomness, no hash-order iteration (the hash tables are
  only used for lookups), and fixed tie-break rules (agents in file order, dependents
  in edge order, ready tasks FIFO). Same input, same output. A test runs a
  scenario twice and compares the results.

## 9. Known limits at the checkpoint

- `priority` and `file=` are parsed and displayed but do not affect scheduling
  yet. The planned MaxHeap ready set will use priority. The planned BST and Trie
  will index files.
- Round-robin assignment does not look at whether an agent is busy. A task can
  wait in a busy agent's line while another agent is idle. That is the intended
  model for this checkpoint, and it is what makes urgent jumps visible.
- The planned structures (section "Data structures" in README.md) are interfaces
  only.
