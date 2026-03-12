# Tasks: Core ls Functionality (001-core-ls-options)

**Input**: Design documents from `/specs/001-core-ls-options/`  
**Branch**: `001-core-ls-options`  
**Date**: 2026-03-10  
**Prerequisites**: plan.md ✅ | spec.md ✅ | research.md ✅ | data-model.md ✅ | contracts/ ✅

**Tech Stack**: C (C99) · libft + ft_printf · Makefile · POSIX APIs  
**Test Strategy**: Shell scripts: `diff <(./ft_ls ...) <(ls ...)` under `LC_ALL=C TZ=UTC0`

---

## Format: `[ID] [P?] [Story?] Description`

- **[P]**: Parallelizable with other [P]-marked tasks in the same phase
- **[US1]–[US7]**: User story label (story phases only)

---

## Phase 1: Setup

**Purpose**: Create project skeleton and shared type definitions.

- [x] T001 Create project directory structure: `src/`, `include/`, `tests/integration/`, `tests/fixtures/`, `libft/` at repository root per plan.md layout
- [x] T002 Write `include/ft_ls.h`: define `t_options`, `t_entry`, `t_dir_ctx`, `t_col_widths` structs and all function prototypes from data-model.md

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Shared infrastructure that ALL user story phases depend on.

**⚠️ CRITICAL**: Phases 3–9 MUST NOT begin until T003 and T004 are complete.

- [x] T003 [P] Implement `src/error.c`: `ft_ls_perror(path, errno)` wrapper writing `"ft_ls: path: strerror\n"` to stderr (FR-025, FR-030), `malloc_fail_exit()` printing error and calling `exit(1)` (FR-029)
- [x] T004 [P] Implement `src/parse_options.c`: `parse_options(argc, argv, t_options*, operands[])` — parse combined (`-la`) and separate (`-l -a`) flag forms (FR-022, FR-023), extract operand list after flags (FR-024), reject unknown flags via `ft_ls_perror` + exit(2)

**Checkpoint**: Error handling and option parsing complete — user story work can begin.

---

## Phase 3: User Story 7 — Build System (Priority: P1)

**Goal**: Makefile compiles ft_ls from scratch; subsequent `make` calls do not relink unchanged files.

**Independent Test**: `make all` → `./ft_ls` exists; `make` again → "Nothing to be done"; modify one `.c` → only that `.o` recompiles; `make fclean` removes all; `make re` rebuilds from scratch.

- [x] T005 [P] [US7] Write `libft/Makefile`: `all` target builds `libft.a` from existing sources in `libft/`; `clean` removes `.o`; `fclean` removes `.o` and `libft.a`; `re` = `fclean` + `all` (FR-040)
- [x] T006 [P] [US7] Write root `Makefile`: `NAME = ft_ls`, `CC = gcc`, `CFLAGS = -Wall -Wextra -Werror`; `all` target delegates to `libft/Makefile` then links `ft_ls`; `clean`/`fclean`/`re` targets (FR-036, FR-037, FR-039)
- [x] T007 [US7] Add automatic dependency tracking to root `Makefile`: generate `.d` files via `-MMD -MP` flags, include them; ensures only changed `.c` files trigger recompilation and relinking (FR-038)

**Checkpoint**: `make all && make` produces "Nothing to be done" — build system verified.

---

## Phase 4: User Story 1 — Basic Directory Listing (Priority: P1) 🎯 MVP

**Goal**: `./ft_ls [dir...]` lists non-hidden files, alphabetically sorted, one per line.

**Independent Test**: `diff <(LC_ALL=C TZ=UTC0 ./ft_ls) <(LC_ALL=C TZ=UTC0 ls)` produces no output in any non-hidden test directory.

- [x] T008 [P] [US1] Implement `src/list_entries.c`: `list_entries(path, t_options*, t_dir_ctx*)` — `opendir`, iterate `readdir`, skip `"."` and `".."` (when `show_all=0`), call `lstat` per entry, populate `t_entry` array in `t_dir_ctx`, accumulate `total_blocks`; `perror`+continue on `lstat` failure (FR-001, FR-002, FR-030)
- [x] T009 [P] [US1] Implement `src/sort_entries.c`: `cmp_name(a, b)` comparator using `ft_strcmp` (byte-wise); `apply_sort(t_dir_ctx*, t_options*)` wrapper calling `qsort` with selected comparator (FR-003)
- [x] T010 [US1] Implement `src/format_basic.c`: `format_basic(t_entry*)` outputs `entry->name` followed by `'\n'` via `ft_printf` (FR-033)
- [x] T011 [US1] Implement `src/print_output.c`: `print_dir(path, t_options*)` — calls `list_entries`, then `apply_sort`, then iterates calling `format_basic` per entry; uses `ft_ls_perror`+return on `opendir` failure (FR-001, FR-027)
- [x] T012 [US1] Implement `src/main.c`: partition `argv` operands into non-dir files (printed first, sorted) and directory operands; for single dir, call `print_dir` with no header; for multiple operands, print `"path:\n"` header before each dir block with blank-line separator; dispatch single-file operands via `lstat`+`format_basic` (FR-002, FR-004)
- [x] T013 [P] [US1] Create `tests/fixtures/` directory tree: `empty_dir/`, `mixed_types/` (regular files with varied names including uppercase), `deep_tree/` with two levels of nested subdirectories; populate with `touch` and `mkdir` in a setup script `tests/fixtures/setup.sh`
- [x] T014 [P] [US1] Create `tests/integration/test_basic.sh`: verify `diff <(LC_ALL=C ./ft_ls tests/fixtures/mixed_types) <(LC_ALL=C ls tests/fixtures/mixed_types)`; test multi-dir operands; test nonexistent path produces stderr error and exit code > 0 (FR-001–FR-004, FR-026, FR-028)

**Checkpoint**: `./ft_ls` and `./ft_ls /tmp` produce output matching system ls for visible files.

---

## Phase 5: User Story 2 — Show Hidden Files (Priority: P2)

**Goal**: `-a` flag includes dot-files, `.`, and `..` in listing output.

**Independent Test**: `diff <(LC_ALL=C ./ft_ls -a tests/fixtures/mixed_types) <(LC_ALL=C ls -a tests/fixtures/mixed_types)` produces no output.

- [x] T015 [P] [US2] Update `src/list_entries.c`: when `opts.show_all == 0` skip entries where `d_name[0] == '.'`; when `show_all == 1` include all entries, synthesise `t_entry` records for `"."` and `".."` via `lstat(".")` and `lstat("..")` and prepend them (FR-005, FR-006)
- [x] T016 [P] [US2] Create `tests/integration/test_hidden.sh`: add hidden files to fixture (`touch mixed_types/.hidden`); verify diff with `ls -a` on directory with hidden files; verify `.` and `..` appear; verify without `-a` they are absent (FR-005, FR-006)

**Checkpoint**: `./ft_ls -a` matches `ls -a` in directories with and without hidden files.

---

## Phase 6: User Story 3 — Detailed File Information (Priority: P2)

**Goal**: `-l` flag shows permission string, nlink, owner, group, size, mtime, and name in aligned columns with `"total N"` header.

**Independent Test**: `diff <(LC_ALL=C TZ=UTC0 ./ft_ls -l tests/fixtures/mixed_types) <(LC_ALL=C TZ=UTC0 ls -l tests/fixtures/mixed_types)` produces no output.

- [x] T017 [P] [US3] Implement `src/format_long.c`: `build_perms_string(t_entry*)` — derive 10-char string from `st_mode`; file type char (`-dlbcps`); rwx bits with setuid→`s/S`, setgid→`s/S`, sticky→`t/T` substitution; store in `entry->perms[11]` (FR-008)
- [x] T018 [P] [US3] Implement `src/format_long.c`: `resolve_owner_group(t_entry*)` — call `getpwuid(st_uid)`; if NULL, format `uid_str` as decimal; call `getgrgid(st_gid)`; if NULL, format `gid_str` as decimal; assign `entry->owner` and `entry->group` pointers to static storage copy (FR-009)
- [x] T019 [P] [US3] Implement `src/format_long.c`: `format_time_field(t_entry*, time_t now, char buf[16])` — compute `six_months_ago = now - 15778476L`; if `mtime > six_months_ago && mtime < now` use `strftime("%b %e %H:%M")` else `strftime("%b %e  %Y")`; result is exactly 12 chars (FR-011, Research R-001)
- [x] T020 [P] [US3] Implement `src/format_long.c`: `format_size_or_dev(t_entry*, char buf[32])` — for regular/link/FIFO/socket files: decimal byte count; for block/char devices: `"major, minor"` string using `major(st_rdev)` and `minor(st_rdev)` (FR-010, FR-013)
- [x] T021 [P] [US3] Implement `src/format_long.c`: `build_display_name(t_entry*, path)` — for symlinks call `readlink()`; on success set `entry->display_name = "name -> target"`; on failure fall back to `entry->name` alone; for non-symlinks `entry->display_name = entry->name` (FR-012)
- [x] T022 [US3] Implement `src/print_output.c`: `compute_col_widths(t_entry**, int n, t_col_widths*)` — single-pass scan: `nlink_w = max(digits(nlink))`, `owner_w = max(strlen(owner))`, `group_w = max(strlen(group))`, `size_w = max(digits(size) or strlen("major, minor"))` (FR-013a, FR-013b)
- [x] T023 [US3] Implement `src/print_output.c`: `print_total_line(blkcnt_t total_blocks)` — display `(total_blocks + 1) / 2` (ceiling division for 1024-byte units); print `"total %llu\n"` via `ft_printf`; if result is 0 print `"total 0\n"` (FR-013c, Research R-002)
- [x] T024 [US3] Implement `src/print_output.c`: `print_long_format(t_dir_ctx*, t_options*)` — call `print_total_line`; for each entry call `ft_printf("%s %*u %-*s %-*s %*s %s %s\n", perms, nlink_w, nlink, owner_w, owner, group_w, group, size_w, size_buf, time_buf, display_name)` using widths from `compute_col_widths`; dispatch to this from `print_dir` when `opts.long_format == 1` (FR-007, FR-007a)
- [x] T025 [P] [US3] Create `tests/integration/test_long_format.sh`: add files of varying sizes, symlinks, a FIFO (`mkfifo`) to fixtures; diff vs `ls -l`; verify `total` line; verify `total 0` for `empty_dir/`; verify symlink arrow format; verify column alignment; verify `UID/GID` numeric fallback can be triggered in test env if possible (FR-007–FR-013c)

**Checkpoint**: `./ft_ls -l` output is byte-for-byte identical to `ls -l` on all fixture directories.

---

## Phase 7: User Story 4 — Recursive Directory Traversal (Priority: P3)

**Goal**: `-R` flag traverses all subdirectories, printing a `"path:"` header before each.

**Independent Test**: `diff <(LC_ALL=C ./ft_ls -R tests/fixtures/deep_tree) <(LC_ALL=C ls -R tests/fixtures/deep_tree)` produces no output.

- [x] T026 [US4] Implement `src/recurse.c`: `recurse_dir(path, t_options*, int is_first)` — call `print_dir` for current directory; collect subdirectory entries from sorted listing; for each subdir: print `"\n"` separator (unless `is_first`), print `"subpath:\n"`, recurse (FR-014, FR-015, FR-016)
- [x] T027 [US4] Update `src/main.c` and `src/print_output.c`: when `opts.recursive == 1`, dispatch to `recurse_dir` instead of `print_dir`; first-level call passes `is_first = 1` to suppress leading blank line (FR-014, FR-015)
- [x] T028 [P] [US4] Update `src/recurse.c`: when `opendir` on a subdirectory returns `EACCES`, call `ft_ls_perror(path, errno)` and continue traversal of remaining sibling directories; set global exit status to 1 (FR-017)
- [x] T029 [P] [US4] Populate `tests/fixtures/deep_tree/`: create at least two levels: `deep_tree/level1a/level2/`, `deep_tree/level1b/`; add files at each level; add a directory with restricted permissions for error handling test
- [x] T030 [P] [US4] Create `tests/integration/test_recursive.sh`: diff `./ft_ls -R` vs `ls -R` on `deep_tree/`; verify blank-line separators between directory blocks; verify permission-denied error to stderr with continuation (FR-014–FR-017)

**Checkpoint**: `./ft_ls -R tests/fixtures/deep_tree` matches `ls -R tests/fixtures/deep_tree`.

---

## Phase 8: User Story 5 — Time-Based Sorting (Priority: P3)

**Goal**: `-t` flag sorts files by `st_mtime` descending; ties broken alphabetically ascending.

**Independent Test**: `diff <(LC_ALL=C TZ=UTC0 ./ft_ls -t tests/fixtures/mixed_types) <(LC_ALL=C TZ=UTC0 ls -t tests/fixtures/mixed_types)` produces no output.

- [x] T031 [P] [US5] Add `cmp_time(a, b)` to `src/sort_entries.c`: primary sort by `st_mtime` descending (newest first); on tie, secondary sort by `ft_strcmp(name_a, name_b)` ascending (FR-018, FR-019, Research R-004)
- [x] T032 [P] [US5] Update `apply_sort()` in `src/sort_entries.c`: select `cmp_time` when `opts.sort_by_time == 1`, otherwise `cmp_name`; apply reverse via negation when `opts.reverse_sort == 1` (FR-018)
- [x] T033 [P] [US5] Create `tests/integration/test_sort_time.sh`: use `touch -d` to create files with known distinct mtimes; verify `./ft_ls -t` order matches `ls -t`; verify identical-mtime tie-breaking alphabetically; verify `-lt` combination (FR-018, FR-019)

**Checkpoint**: `./ft_ls -t` and `./ft_ls -lt` match system ls on time-stamped fixtures.

---

## Phase 9: User Story 6 — Reverse Sort Order (Priority: P3)

**Goal**: `-r` flag reverses the active sort (name or time); works in all option combinations.

**Independent Test**: `diff <(LC_ALL=C ./ft_ls -r tests/fixtures/mixed_types) <(LC_ALL=C ls -r tests/fixtures/mixed_types)` produces no output. Same for `-tr` and `-ltr`.

- [x] T034 [P] [US6] Verify reverse logic in `apply_sort()` in `src/sort_entries.c`: when `opts.reverse_sort == 1`, negate comparator return value before passing to `qsort`; this applies to both `cmp_name` and `cmp_time` (FR-020, FR-021)
- [x] T035 [P] [US6] Confirm `-tr` secondary sort: when both `-t` and `-r` are set, `cmp_time` is negated — verify `cmp_time` tie-breaking (strcmp ascending) also reverses to descending; update `cmp_time` to accept direction parameter or apply negation at `qsort` wrapper level (FR-020, FR-021, Research R-004)
- [x] T036 [P] [US6] Create `tests/integration/test_sort_reverse.sh`: verify `./ft_ls -r`, `./ft_ls -tr`, `./ft_ls -ltr`, `./ft_ls -lr` each match corresponding `ls` invocation; verify identical-mtime reverse secondary sort (FR-020, FR-021)

**Checkpoint**: All reverse-sort combinations (`-r`, `-tr`, `-lr`, `-ltr`) match system ls output.

---

## Final Phase: Polish & Cross-Cutting Concerns

**Purpose**: Integration, robustness, and spec compliance verification.

- [x] T037 [P] Create `tests/integration/run_all.sh`: master test runner that sources all `test_*.sh` scripts, counts pass/fail, exits 0 only if all pass; print `LC_ALL=C TZ=UTC0` reminder header
- [x] T038 [P] Create `tests/integration/test_edge_cases.sh`: add `tests/fixtures/mixed_types/` entries for broken symlink, FIFO (`mkfifo`), socket; verify `-l` shows correct type char (`l`, `p`, `s`) and no crash; verify file deleted between readdir and stat is skipped gracefully (ENOENT tolerance in `list_entries.c`)
- [x] T039 Verify no-relink guarantee: `make all`, then `touch src/format_basic.c`, then `make` — confirm only `format_basic.o` and the final link step run; confirm no other `.o` files are regenerated; fix Makefile if `.d` files are missing or stale
- [x] T040 Audit `src/list_entries.c` for TOCTOU tolerance: wrap `lstat()` call in check for `ENOENT` — if file vanishes between `readdir` and `lstat`, skip entry and continue without error (per edge case spec)
- [x] T041 Review all `malloc()` / `ft_strdup()` / dynamic allocation call sites across `src/`: every NULL return MUST call `malloc_fail_exit()` from `error.c` (FR-029); confirm no silent NULL-pointer dereferences

---

## Dependencies

```
Phase 1 (Setup)
    └── Phase 2 (Foundational)
            ├── Phase 3 (US7: Makefile) ←── compiles all subsequent phases
            └── Phase 4 (US1: Basic Listing)
                    └── Phase 5 (US2: Hidden Files) ← patch to list_entries.c
                            └── Phase 6 (US3: Long Format) ← new print path
                                    └── Phase 7 (US4: Recursive) ← new traversal
                                            ├── Phase 8 (US5: Time Sort) ← new comparator
                                            └── Phase 9 (US6: Reverse Sort) ← modifier
                                                        └── Final Phase (Polish)
```

**User story independence**:

- US2 (Hidden Files): only touches `list_entries.c` filter; US1 remains intact.
- US3 (Long Format): adds new print path; US1 basic path untouched.
- US4 (Recursive): wraps existing `print_dir`; US1 non-recursive path untouched.
- US5 (Time Sort): adds comparator to `sort_entries.c`; name sort path untouched.
- US6 (Reverse Sort): adds negation modifier; tested independently of US5.

---

## Parallel Execution Examples

### Phase 2 (Foundational)

```bash
# Team members work simultaneously:
# Dev A: src/error.c (T003)
# Dev B: src/parse_options.c (T004)
```

### Phase 3 (US7 Build System)

```bash
# Dev A: root Makefile (T006) + dependency tracking (T007)
# Dev B: libft/Makefile (T005)
```

### Phase 4 (US1 — after T002 complete)

```bash
# Dev A: src/list_entries.c (T008)
# Dev B: src/sort_entries.c (T009)
# Then: T010, T011, T012 sequentially; T013, T014 in parallel
```

### Phase 6 (US3 — after T022 data model clear)

```bash
# Dev A: build_perms_string (T017) + resolve_owner_group (T018)
# Dev B: format_time_field (T019) + format_size_or_dev (T020)
# Dev C: build_display_name (T021)
# Then: T022 → T023 → T024 sequentially; T025 in parallel with T024
```

---

## Implementation Strategy

### MVP Scope (Phase 1–4 only)

Complete Phases 1–4 to deliver a fully functional basic directory listing:

- `./ft_ls` lists current directory
- `./ft_ls /path` lists given directory
- Multiple directory operands with headers
- Alphabetical sort
- Error handling for missing/inaccessible directories

**Estimated tasks for MVP**: T001–T014 (14 tasks)

### Incremental Delivery

Each phase produces a testable increment:

| Phase   | Deliverable   | Test command                      |
| ------- | ------------- | --------------------------------- |
| 4 (US1) | Basic listing | `diff <(./ft_ls .) <(ls .)`       |
| 5 (US2) | Hidden files  | `diff <(./ft_ls -a .) <(ls -a .)` |
| 6 (US3) | Long format   | `diff <(./ft_ls -l .) <(ls -l .)` |
| 7 (US4) | Recursive     | `diff <(./ft_ls -R .) <(ls -R .)` |
| 8 (US5) | Time sort     | `diff <(./ft_ls -t .) <(ls -t .)` |
| 9 (US6) | Reverse sort  | `diff <(./ft_ls -r .) <(ls -r .)` |

### Key Technical Reminders

- **Time threshold constant**: `15778476L` seconds (not 180 days) — Research R-001
- **Total blocks unit**: `(sum(st_blocks) + 1) / 2` for 1024-byte GNU display — Research R-002
- **Sort order**: `ft_strcmp` byte-wise under `LC_ALL=C`; uppercase < lowercase — Research R-004
- **Multi-operand**: non-dir operands first (sorted), then dirs with headers — Research R-005
- **No `printf` family**: all output through `ft_printf` (FR-032a)
- **`lstat` not `stat`**: always use `lstat` to show symlinks themselves (FR-012)
- **`getpwuid`/`getgrgid` return static storage**: copy strings before next call — data-model.md
