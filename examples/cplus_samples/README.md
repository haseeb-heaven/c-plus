# Goose sample suite, ported to C+

Original C+ (modern safe mode) ports inspired by
[aardappel/goose](https://github.com/aardappel/goose) samples/. The Goose
sources were read as a specification of what each program demonstrates;
the code here is newly written for C+ and uses its datastack, RAII and
checked-allocation facilities rather than translating Goose syntax.

These are not byte-identical to Goose's expected/*.out: they are
independent implementations with deterministic C+ output. The gate verifies
determinism and guards against output drift, not cross-language byte parity.

## Sample map

| Goose sample | C+ port | What the C+ version demonstrates |
| --- | --- | --- |
| 01_tour.goose | 01_tour.cp | scalars, fixed and managed arrays, slices via pointer+length, structs, status-returning division, range-for, print |
| 02_memory.goose | 02_memory.cp | C+ data stack with stdlib_scratch_scope, bounded checked allocations, scope rewind, flat records, slot reuse |
| 03_strings.goose | 03_strings.cp | byte builders with checked snprintf, trim/split/find/join, parsing, UTF-8 counting, inline strings in structs |
| 04_errors.goose | 04_errors.cp | trailing-status parse, found-flag lookup, deep error propagation through a status struct, invariant checks |
| 06_functions.goose | 06_functions.cp | small reusable functions in place of generics/HoFs, class methods with self, stable comparisons, caller-owned output |
| 07_sieve.goose | 07_sieve.cp | byte flags in a managed allocation, tight sieve, last-digit buckets, twin pairs, wrapping unsigned checksum |
| 09_sorting.goose | 09_sorting.cp | insertion sort, recursive merge sort with caller scratch, binary search, LCG data, stable struct sorting |
| 10_sudoku.goose | 10_sudoku.cp | backtracking with 9-bit row/column/box masks and a fewest-candidates heuristic, flat state struct |
| 11_maze.goose | 11_maze.cp | shortest paths on a flat byte grid: grow-only BFS queue and a bounded binary heap with stable (cost, cell) Dijkstra order |
| 12_huffman.goose | 12_huffman.cp | frequency counting, tree links as indices in one managed array, stable (weight, index) heap order, bit packing and decoding |
| 13_linked_list.goose | 13_linked_list.cp | doubly linked list with a sentinel and slot freelist using bounded integer indices, move-to-front, reverse walk |
| 14_bst.goose | 14_bst.cp | BST in a managed node array with integer child links, duplicate counts, recursive walks, height and range query |
| 15_word_freq.goose | 15_word_freq.cp | embedded deterministic text, in-place lowercase, bounded dictionary of word slices, count sort, tabulated report |
| 16_records.goose | 16_records.cp | flat order records in managed arrays, item parsing, per-customer and per-SKU aggregation, money formatting |
| 17_calc.goose | 17_calc.cp | tokenizer, recursive-descent parse and evaluation with variables and deep errors reported through one status struct |
| 18_json.goose | 18_json.cp | JSON document in a flat node pool with index links, pretty and compact printing, queries and byte-position syntax errors |
| 19_vm.goose | 19_vm.cp | hand-assembled bytecode, flat instruction array, bounded operand stack and a deterministic dispatch loop |
| 20_life.goose | 20_life.cp | Conway's Life on a torus with two bounded byte grids, deterministic LCG soup, ASCII frames |
| 30_mini_minecraft.goose | 30_mini_minecraft.cp | seeded block terrain with a coordinate hash, FNV world checksum, daylight, DDA-style ray, mining/crafting chain and fixed-step gravity/jump in a `BlockWorld` class with managed grid and datastack scratch |
| 31_mini_doom.goose | 31_mini_doom.cp | synthetic 16x16 maze, DDA wall rays and ASCII depth strips, LCG-driven weapon damage, enemy pursuit and pickups over 240 deterministic ticks in a `MazeGame` class |


The two game ports are deterministic simulations, not renderers: instead of
opening a window or drawing GPU frames they advance fixed simulation ticks
and print ASCII ray strips, state snapshots and FNV checksums. That keeps the
same gameplay logic under test while making output byte-stable headlessly.
| 25_serialize.goose | 25_serialize.cp | self-relative byte offsets in a fixed record image, framing and link verification, index reload, tamper refusal |
| 26_file_tree.goose | 26_file_tree.cp | N-ary tree of pool slots with child runs, bounded freelists, subtree release, add/remove/move listings |
| 32_pool_worker_snapshots.goose | 32_pool_worker_snapshots.cp | flat pool snapshot copied by value, worker rebuilds slot and slice pools, parent state unchanged |


gs.hp holds small header-only helpers shared by the ports (deterministic
LCG, bounded slice copy, int-slice printing, ASCII lowercase).

## Gate

From the repository root, with build-alpha/c+ already built:

    tests/cplus_samples/run.sh

The runner compiles each source with
"c+ build <file>.cp --default --sanitize=none -I<repo-root>", runs it twice,
requires empty stderr, compares the two runs and compares against
tests/cplus_samples/expected/<name>.txt. It prints
CPLUS_SAMPLES <cases> <pass> <fail> and exits non-zero on any failure.
Set CPLUS=/path/to/c+ to use a different compiler binary.
