# C+ Examples

Start with these 8 short, self-contained examples:

| File | Topic | Compile & Run |
|---|---|---|
| `example_001_arrays.cp` | Fixed-size `array<T, N, stack>` | `c+ examples/example_001_arrays.cp -o /tmp/ex1 && /tmp/ex1` |
| `example_002_strings.cp` | Arena-backed `string<arena>` | `c+ examples/example_002_strings.cp -o /tmp/ex2 && /tmp/ex2` |
| `example_003_vectors.cp` | Data-stack `vector<int, data_stack>` | `c+ examples/example_003_vectors.cp -o /tmp/ex3 && /tmp/ex3` |
| `example_004_maps.cp` | Ordered `map<int, int, arena>` | `c+ examples/example_004_maps.cp -o /tmp/ex4 && /tmp/ex4` |
| `example_005_sets.cp` | Ordered `set<int, arena>` | `c+ examples/example_005_sets.cp -o /tmp/ex5 && /tmp/ex5` |
| `example_006_lists.cp` | Pool-backed `list<int, pool>` | `c+ examples/example_006_lists.cp -o /tmp/ex6 && /tmp/ex6` |
| `example_007_nested_ctl.cp` | Nested `vector<string<arena>, data_stack>` | `c+ examples/example_007_nested_ctl.cp -I. -Ithird_party/ctl -o /tmp/ex7 && /tmp/ex7` |
| `example_008_raii_scope.cp` | Scope-based RAII cleanup | `c+ examples/example_008_raii_scope.cp -o /tmp/ex8 && /tmp/ex8` |

## Additional Folders

- `cplus_stl/` — Full STL/CTL container matrix and compatibility gates.
- `cplus_samples/` & `cplus_syntax/` — Core C+ syntax and safety feature demos.
- `stdlib_migration/` — Checked `_s` vs modern zero-heap migration examples.
- `raylib_demos/`, `nuklear_gui/`, `microui/`, `doom_pico_cplus/`, `craft_cplus/` — Real C ABI GUI and game demos.
