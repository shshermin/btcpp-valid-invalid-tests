# BT.CPP Design-Time Error Detection

Companion code for evaluating which structural and semantic errors
[BehaviorTree.CPP](https://github.com/BehaviorTree/BehaviorTree.CPP)
(v4, BTCPP_format="4") detects when a behaviour-tree XML is loaded
— i.e. at *design time*, before any tick executes.

## Repository layout

| File | Purpose |
|---|---|
| `APTree.xml` | **Valid** behaviour tree — loads and runs successfully |
| `APTreeInvalid.xml` | **Invalid** behaviour tree — contains intentional errors (see catalogue below) |
| `src/main.cpp` | Loader: reads an XML file, registers nodes, and reports design-time errors |
| `include/bt_test_nodes.h` | Minimal C++ stubs for every custom node type used in the XML models |
| `CMakeLists.txt` | Build configuration (requires BT.CPP ≥ 4) |



## Prerequisites

* CMake ≥ 3.16
* A C++17 compiler (MSVC 2019+, GCC 9+, Clang 10+)
* BehaviorTree.CPP v4 installed (e.g. via [vcpkg](https://vcpkg.io))

## Build

```bash
cmake -S . -B build            # add -DCMAKE_TOOLCHAIN_FILE=... for vcpkg
cmake --build build
```

## Run

```bash
# Valid tree → should print execution trace and exit 0
./build/bt_error_check APTree.xml

# Invalid tree → should print DESIGN-TIME ERROR and exit 2
./build/bt_error_check APTreeInvalid.xml
```

Convenience CMake targets:

```bash
cmake --build build --target run_valid
cmake --build build --target run_invalid
```

## Error catalogue — `APTreeInvalid.xml`

Each intentional error is tagged with an **EID** comment in the XML.

| EID | Error category | Description | BT.CPP detectable? |
|-----|---------------|-------------|---------------------|
| EID1 | Action with child | An action node (`PlaceHL`) must not have any children — actions are leaf nodes | Yes |
| EID2 | Missing required port | `PlaceHL` requires three properties (`object`, `location`, `robot`) but only two are provided | Yes |
| EID3 | Missing re-planning fallback | No fallback node and backup subtree are defined for re-planning | No (domain-level) |
| EID4 | Planning service on action | A planning service is attached to an action node — not applicable to BT.CPP (planning services are not modelled explicitly) | N/A |
| EID5 | Decorator with >1 child | `ContextSetter` (a decorator) has more than one child — BT.CPP decorators allow exactly one | Yes |
| EID6 | Undeclared variable | `plate2` is not declared; in BT.CPP, the corresponding blackboard key must be defined manually | No (runtime) |
| EID7 | Blackboard key typo | `location_place_targt` — misspelled blackboard key (`target` → `targt`) causes a mismatch across subtrees | No (runtime) |
| EID8 | Type mismatch | `PickUp` expects an Element (beam/plate) but receives a tool instance (`VacuumGripper vg1`) | No (domain-level) |
| EID9 | Unregistered action | The action `Pass` is not registered as a valid action in the domain | Context-dependent |
| EID10 | Unregistered type | Variable `column1` is of type `Column`, which is not registered in the domain | No (domain-level) |
| EID11 | Syntax error | A required closing slash (`/`) is missing in the BT.CPP XML model | Yes |
| EID12 | Parameter order | `PickUpHL` expects an element as its first parameter but a location is provided — not applicable to BT.CPP since XML does not enforce parameter order | N/A |
| EID13 | XML case error | Root element `<Root>` (capital R) vs closing tag `</root>` — XML is case-sensitive | Yes |
| EID14 | Invalid option value | Typo in `SIGNaL` — BT.CPP cannot validate string values against an enumeration at design time; results in a runtime failure | No (runtime) |
| EID15 | XML case error (dup) | Same as EID13 — case mismatch between opening and closing tags | Yes |
| EID16 | Resource conflict | The robot is already holding an object and cannot pick up another | No (domain-level) |
| EID17 | Undefined action in domain | `PlaceHL` is not defined in the domain file used by the planner | No (domain-level) |
| EID18 | Shared resource in parallel | Partially ordered (parallel) actions share the same resource | No (domain-level) |
| EID19 | Semantic order violation | A place action is executed before the corresponding pick action | No (domain-level) |

> **Note:** EID13 (mismatched XML tags) causes the XML parser to
> reject the file before BT.CPP can perform any semantic checks.
> To test the deeper structural errors independently, fix the
> `<Root>` → `<root>` tag so that parsing proceeds further.


This code is provided as supplementary material for research purposes.
