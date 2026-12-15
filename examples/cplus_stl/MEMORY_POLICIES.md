# Memory policies in one page

The same `vector<T, policy>` API can take its bytes from four places.  Only
the memory source changes, not the CRUD operations.

| policy | What it is | Freeing | Best for |
|---|---|---|---|
| `vector<T>` (default) | managed heap | per object / `drop` | general use, mixed lifetimes |
| `vector<T, arena>` | bump/region allocator, chained segments | the whole region at once (`reset`/scope exit) | many objects that live and die together |
| `vector<T, pool>` | fixed-size slots on an intrusive free list | return one slot at a time, O(1) | many same-size objects with churn |
| `vector<T, datastack>` | LIFO scratch stack, chained segments | reverse order / scope rewind | temporaries, parsing, scratch buffers |

## The actual difference

- **Lifetime granularity** - heap frees individual objects; arena frees
  everything in the region at once; pool recycles individual fixed-size
  slots; datastack must free in LIFO order.
- **Cost per operation** - heap has allocator bookkeeping and fragmentation;
  arena is a pointer bump; pool is a free-list pop/push; datastack is a
  pointer bump with a scope mark.
- **Fragmentation** - arena and datastack do not fragment (they only grow or
  rewind); pool has no fragmentation inside a size class; the heap can.
- **Wrong policy is a correctness issue** - freeing an arena object
  individually is not a thing; holding a datastack pointer after its scope
  drops is a use-after-free.

## See it running

`examples/cplus_stl/memory_allocators_crud.cp` runs the identical
Create/Read/Update/Delete sequence on all four policies and prints every step.

`examples/cplus_stl/mini_minecraft_policies.cp` is the 3D voxel game sample
ported to C+ using `arena` for the world, `pool` for the inventory slots and
`datastack` for per-frame daylight samples.

```sh
./build/c+ examples/cplus_stl/memory_allocators_crud.cp --default \
    --sanitize=none -I. -o /tmp/memory_crud && /tmp/memory_crud
```
