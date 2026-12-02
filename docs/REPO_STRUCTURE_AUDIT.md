# C+ Repository Structure Audit & Consolidation Plan

**Repository:** `haseeb-heaven/c-plus`  
**Target Branch:** `alpha-version`  
**Audit Date:** 2026-12-02  

## 1. Architectural Boundaries (Preserved)

Core subsystems remain strictly separated:
- `compiler/` — C+ lexer, rewriter, STL lowering, safety analyses, driver
- `runtime/` — ABI-neutral C+ runtime & headers (`runtime/include/cplus/*.h`)
- `libc/` — Checked/Safe-CRT implementation
- `stdlib/` — C+ standard library policies, scoped containers, and `cplus_stl/*.hp`
- `third_party/` — Vendored upstream libraries (`third_party/ctl/` with MIT license & provenance)
- `tests/` — Regression, fuzz, ABI, standards, and STL matrix suites

## 2. Before / After Tree Summary

### Before (key audited areas)
- `docs/`: 38+ root markdown files including 6 superseded `FINAL_*` and `AGENT2_*` status/handoff snapshots alongside active `README.md`, `REPO_LAYOUT.md`, `STATUS.md`, `ROADMAP.md`
- `.commandcode/`: `.commandcode/taste/taste.md` (1 file, 0 code/CI/test references)
- `CONTRIBUTING.md`: referenced obsolete `develop`/`features/<topic>`/`./demos/run_demos.sh` flow
- `.gitignore`: contained 8 duplicate ignore lines

### After
- `docs/`: Active documentation only (`README.md`, `REPO_LAYOUT.md`, `STATUS.md`, `ROADMAP.md`, `REPO_STRUCTURE_AUDIT.md`, `cplus/CTL_TRACEABILITY.md`), with superseded snapshots archived under `docs/archive/`
- `.commandcode/`: Removed (zero references in build, CI, or tests)
- `CONTRIBUTING.md`: Aligned with `alpha-version`, `develop`, `main`, and real test entry points (`ctest`, `tests/cplus_stl/run_all.sh`, `tests/cplus_stl/run_matrix.sh`)
- `.gitignore`: Deduplicated

## 3. KEEP / MERGE / ARCHIVE / DELETE Matrix

| Path | Action | Reason | Last Relevant Commit | References Found | Replacement / Proof |
|---|---|---|---|---|---|
| `compiler/`, `runtime/`, `libc/`, `stdlib/`, `third_party/`, `tests/` | **KEEP** | Core architectural boundaries | Active | CMake, CI, all runners | — |
| `external_projects/` (`cli_app`, `game_a`, `game_b`) | **KEEP** | Actively compiled & diff-tested unmodified C99/C23 baselines | `81d411ad` | `tests/c_standards/c99/run.sh`, `tests/c_standards/c23/run.sh`, `RESULTS.md` | Required by C99/C23 compliance gates |
| `scripts/` (`build_safecrt.sh`, `build_safe_recover.sh`) | **KEEP (defer move)** | Referenced by 28+ workflows/tests | Active | `.github/workflows/{release,libc-crt,release-assets}.yml`, 25+ `tests/*.sh` | Moving requires cross-CI PR; kept in place |
| `proof/` | **KEEP** | Unique screenshots, transcripts, and `run_proof.py` / `report.py` verification evidence | `e622d6b4` | `proof/README.md`, `docs/` | Preserved to avoid losing unique evidence |
| `benchmarks/` | **KEEP (defer merge)** | Independent Rust vs C+ methodologies (`cplus_vs_rust`, `rust_vs_cplus`, `scoped_bump`, `six_way`) | Active | `benchmarks/README.md`, `run_bench.sh` | Preserved per rule against dropping methodologies |
| `examples/` vs `apps/` | **KEEP** | `examples/` holds user-facing `.cp` examples & `cplus_stl/matrix/`; `apps/` holds full app ports & `legacy_examples/` | Active | `tests/cplus_stl/*.sh`, `tests/run_all_evidence.sh` | Distinct roles; shims still tested by `run_seq.sh` |
| `docs/AGENT2_FINAL_STATUS_2026_11_25.md` | **ARCHIVE** (`docs/archive/`) | Superseded agent handoff snapshot | `ad435a55` (2026-11-25) | `docs/` index only | Replaced by `docs/STATUS.md` |
| `docs/AGENT2_FOCUS.md` | **ARCHIVE** (`docs/archive/`) | Superseded agent focus note (guardrails live in `AGENTS.md`) | `a1d2be00` (2026-11-28) | None in build/CI | Replaced by `AGENTS.md` |
| `docs/FINAL_ABI_SAFE_DELIVERY.md` | **ARCHIVE** (`docs/archive/`) | Historical delivery snapshot | `81d411ad` (2026-11-28) | None in build/CI | Replaced by `docs/ABI_SAFE_LAYER.md` & `docs/STATUS.md` |
| `docs/FINAL_DELIVERY_REPORT.md` | **ARCHIVE** (`docs/archive/`) | Historical delivery snapshot | `81d411ad` (2026-11-28) | None in build/CI | Replaced by `CHANGELOG.md` & `docs/STATUS.md` |
| `docs/FINAL_EVIDENCE.md` | **ARCHIVE** (`docs/archive/`) | Historical #211-#222 snapshot | `e622d6b4` (2026-11-28) | None in build/CI | Replaced by `docs/STATUS.md` |
| `docs/FINAL_EXPANDED_DELIVERY.md` | **ARCHIVE** (`docs/archive/`) | Historical delivery snapshot | `5653e1a6` (2026-11-25) | None in build/CI | Replaced by `docs/STATUS.md` |
| `.commandcode/taste/taste.md` | **DELETE** | Unused external assistant scratch file; zero project config/CI/test refs | `62f9f4c4` (2026-11-26) | 0 references in `CMakeLists.txt`, `.github/`, `tests/`, `compiler/` | Verified build & tests unaffected |
| `CONTRIBUTING.md` | **UPDATE** | Referenced non-existent `./demos/run_demos.sh` & omitted `alpha-version` | — | Root doc | Updated to `alpha-version` + real test commands |
| `.gitignore` | **UPDATE** | Contained 8 duplicate ignore lines (`demos/**/out/`, `tests/**/bin/`, etc.) | — | Git root | Deduplicated |

## 4. Unresolved Decisions (Deferred Safely)
1. **Relocating `scripts/` (`build_safecrt.sh`, `build_safe_recover.sh`)**: Deferred to a dedicated CI-coordinated PR because `.github/workflows/{release,libc-crt,release-assets}.yml` and 25+ test scripts invoke `sh scripts/build_safecrt.sh` directly.
2. **Consolidating `benchmarks/` Rust comparison trees**: `cplus_vs_rust`, `example_rust_compare`, `rust_equivalent`, `rust_examples`, and `rust_vs_cplus` use distinct benchmark harnesses and inputs; kept intact rather than risking loss of independent methodologies.
