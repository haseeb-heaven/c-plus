# Data-race and lock-discipline model

Non-normative companion to
[the language specification](../cplus-0.3-spec.md) §6 and §17. It records what
C+ enforces today about concurrency, the model the current heuristics
approximate, and what a checker that enforced the model would need.

## 1. What is enforced today

| Rule | Diagnostic | Observed |
| --- | --- | --- |
| A thread entry function writes a shared global | `[CPLUS-FFI] unsynchronized write to shared global '<g>' in thread function '<f>'` and `multiple threads mutate shared global '<g>' without synchronization` | rejected (STRICT) |
| The same object is passed to two `pthread_create` calls | `[CPLUS-BORROW] unsynchronized shared state passed to multiple threads: '<p>'` | rejected (STRICT) |
| A stack object is passed to a thread | `[CPLUS-BORROW] stack borrow passed to thread: '<p>'` | rejected (STRICT) |
| Unlock without a matching lock in the same function | `mutex '<m>' is unlocked without a matching lock in this function` | warned (fatal by default) |
| Two functions acquire the same pair of mutexes in opposite order | `inconsistent lock order: '<a>' and '<b>' are acquired in opposite orders by different functions; potential deadlock` | warned (fatal by default) |
| A resource released and then used, moved or aliased across a call | `CPLUS-OWNER` / `CPLUS-LIFETIME` rules (ownership model) | rejected |

These are heuristics over argument and global shapes, not a happens-before
analysis. A direct unsynchronized access through a global pointer from a thread
entry function is diagnosed (`[CPLUS-RACE] DETECTED unsynchronized read of
shared location 'g.value'`), but the same access through a same-TU helper is
still accepted — the clearest remaining gap, reproduced on this host:

```c
static struct counter *g;                 /* shared through a global pointer */
static void bump(struct counter *c) { c->value++; }
static void *worker(void *arg) {
  for (int i = 0; i < 1000; i++) bump(&g);   /* two workers, no lock */
  return NULL;
}
/* c+ check --strict: accepted (no race diagnostic) */
```

The object reaches the workers only through a global, and the write happens in
a helper, so the interprocedural summary does not connect `bump(&g)` to the
shared location.

## 2. The model

- **Memory location** — an object identified by address: a global, a stack
  object, a heap block or one of its fields.
- **Access event** — one read or write of a location by one thread.
- **Happens-before** — the partial order C11 defines: thread start/join,
  mutex lock/unlock, condition-variable handoff, atomic release/acquire on the
  same atomic object.
- **Data race** — two access events to the same location, by different threads,
  at least one a write, not ordered by happens-before (the C11 definition).
- **Lock discipline** — for every mutex, an unlock has a matching prior lock on
  the same thread, and all functions acquire mutexes in one global order.

The two rules the model states:

- **R-1 (no data races).** No two conflicting access events to one location may
  be unordered by happens-before.
- **R-2 (lock discipline).** Locks are matched, released on every path, and
  acquired in a consistent order.

## 3. What a checker would need

For R-1 (a race detector in the compiler, not a runtime tool):

1. **Memory locations and aliasing.** Two pointers must be provably distinct or
   approximable to the same object: this reuses the alias classes from the
   borrow model and needs field sensitivity for structs and arrays.
2. **Thread identification.** `pthread_create` / `thrd_create` entry points,
   including entry through a wrapper or a function pointer; the current rule
   only recognises the literal entry function and argument shapes.
3. **Escape and sharing facts.** Which heap blocks and globals can be reached
   by more than one thread: by pointer argument (recognised today), by a global
   pointer (the reproducer above), through a struct field, or by capture.
4. **A happens-before model.** Either a lockset analysis (which locks are held
   at each access; conservative but local) or vector clocks (precise, needs
   summaries). Today there is no lock state carried across calls — `heldLocks_`
   is per function.
5. **Synchronisation contracts.** `pthread_mutex_lock/unlock`,
   `pthread_cond_wait`, `thrd_*` and C11 atomics need effect summaries: what
   they order and what they read/write. This is the contract mechanism already
   used for libc effects.
6. **Interprocedural summaries.** A thread entry called from another TU, or a
   lock taken in a callee, has to reach the call site; sibling inputs can be
   summarized the way cross-TU free effects now are, libraries cannot.

For R-2 the checker additionally needs the per-function lock state to be
composed across calls (lock taken in `f`, released in `g`) and every path
through the function to be checked for balanced release.

## 4. Does the model need a language or ABI change?

- **No ABI change.** Threads, mutexes and atomics are ordinary C objects and
  functions; the rules are about how they are used.
- **No new syntax for R-1/R-2 as stated.** The facts come from existing C
  constructs (`pthread_*`, `<threads.h>`, `<stdatomic.h>`); atomics are already
  available through the host header.
- **A checker that only accepts what it can verify would need a way to state
  intent.** An unknown external function that is in fact thread-safe, or a
  function-pointer entry, cannot be proven from its body. As with the borrow
  model, that needs a contract (the existing JSON contracts) or an annotation —
  an annotation would be a new language feature and is not part of this model.

## 5. Suggested order if this is implemented

1. extend the sharing rule to objects reachable through a global pointer (the
   reproducer above), reusing the alias classes;
2. summarize sibling thread entry and lock effects;
3. carry lock state across single-level calls so R-2 is checked on both sides;
4. only then a lockset analysis for R-1, which needs the facts above first.

## 6. Relationship to the runtime

A runtime detector (TSan) exists in the toolchain matrix but is not a C+
guarantee: on this host the driver probe rejects `--sanitize=thread`
(`docs/LIMITATIONS.md` §2), and TSan runs only in CI. Nothing in this model
claims a runtime check.
