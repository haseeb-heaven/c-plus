# Branching and contribution workflow

## Branches

| branch | purpose |
| --- | --- |
| `main` | **stable releases only**. Default branch. Never commit work-in-progress here. |
| `master` | legacy alias of `main`, kept for tooling that expects that name. |
| `alpha-version` | active alpha release integration branch. |
| `develop` | integration branch for stabilized changes. |
| `features/*` / `feat/*` | topic branches opened as PRs into `alpha-version` or `develop`. |

## Rules

1. Do all development on a topic branch (`feat/<topic>` or `fix/<topic>`) off `alpha-version` (or `develop` when stabilizing).
2. Never push directly to `main`/`master` with unreviewed changes.
3. Keep commits small and focused (< 300 lines changed per `AGENTS.md`).
4. Every behaviour change must include executable verification:
   `ctest --test-dir build --output-on-failure`, `tests/cplus_stl/run_all.sh`, and `tests/cplus_stl/run_matrix.sh`.
5. Design decisions the guardrails do not cover — module boundaries, naming, test shape, refactor scope — follow [docs/engineering/CODE_QUALITY.md](docs/engineering/CODE_QUALITY.md).

## Local setup

```sh
git clone https://github.com/haseeb-heaven/c-plus.git
cd c-plus
git checkout develop
```

## Typical change

```sh
git checkout develop
git pull
git checkout -b features/my-change
# edit, build, test
git add <specific files>
git commit -m "feat: describe the change"
git push -u origin features/my-change
# open PR: features/my-change -> develop
```

After the PR is green and merged, `develop` is the integration state. A
release is a separate PR from `develop` into `main`.

## Verification before any release PR

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target c+ -- -j4
ctest --test-dir build --output-on-failure
CPLUS_BIN=./build/c+ sh tests/cplus_stl/run_all.sh
CPLUS_BIN=./build/c+ sh tests/cplus_stl/run_matrix.sh
```
