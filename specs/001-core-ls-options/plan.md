# Implementation Plan: Core ls Functionality (001-core-ls-options)

**Branch**: `001-core-ls-options` | **Date**: 2026-03-10 | **Spec**: [specs/001-core-ls-options/spec.md](spec.md)
**Input**: Feature specification from `/specs/001-core-ls-options/spec.md`

## Summary

Implement a POSIX-compliant `ft_ls` CLI utility in C that supports `-l`, `-R`, `-a`, `-t`, `-r` options with behavioral parity to system `ls`. Output uses `ft_printf` from a custom `libft` library. The project is built via Makefile with proper dependency tracking and no-relink optimization.

## Technical Context

**Language/Version**: C (C99, POSIX.1-2024 / IEEE Std 1003.1 environment)  
**Primary Dependencies**: libft (custom utility library providing ft_printf), POSIX headers (dirent.h, sys/stat.h, pwd.h, grp.h, time.h)  
**Storage**: N/A (read-only file system traversal via POSIX APIs)  
**Testing**: Shell scripts comparing `./ft_ls` output against system `ls` (controlled with `LC_ALL=C TZ=UTC0`)  
**Target Platform**: Linux (POSIX-compliant, tested on GNU/Linux)  
**Project Type**: CLI utility  
**Performance Goals**: List 1000+ file directories in <1 second  
**Constraints**: Only allowed functions from FR-032 + libft; no standard `printf` family; no relink without source changes; single-column non-long format only  
**Scale/Scope**: ~10 source modules, single executable, libft as sub-library

## Constitution Check

_GATE: Must pass before Phase 0 research. Re-check after Phase 1 design._

**Constitution Compliance Checklist**:

- [x] **POSIX Standards Compliance**: All requirements mapped to IEEE Std 1003.1 ls utility. FR-001 to FR-035 directly correspond to POSIX-mandated behaviors (option semantics, output format, sort order, error handling, exit codes).
- [x] **Test-First Development**: Acceptance scenarios defined for all 7 user stories. Test strategy is behavioral parity against system `ls` under `LC_ALL=C TZ=UTC0`. Tests precede implementation per constitution Principle III.
- [x] **Modular Architecture**: Clear module boundaries identified: `parse_options`, `list_entries`, `sort_entries`, `format_long`, `format_basic`, `print_output`, `error`, `recurse`. Each is independently testable (FR-007, FR-018, FR-020 decompose cleanly across modules).
- [x] **Correctness Over Performance**: 43 functional requirements cover edge cases: broken symlinks (FR-012), special files (FR-013), permission errors (FR-017, FR-027), UID/GID resolution failure (FR-009), empty directories (FR-013c), identical timestamps (FR-019).
- [x] **Explicit Error Handling**: Stderr requirements in FR-025 to FR-030. perror/strerror mandated (FR-030). Exit status rules defined (FR-028). Memory failure handling specified (FR-029).

**Gate evaluation**: ✅ ALL PASS — no violations. Proceeding to Phase 0.

**Post-Design Re-check (Phase 1 complete)**:

- [x] **POSIX Standards Compliance**: Data model (`t_entry.perms`) directly encodes all 7 POSIX file types and special permission bits (setuid/setgid/sticky). `t_options` maps 1-to-1 with POSIX ls flags. CLI contract references POSIX spec section for each option.
- [x] **Test-First Development**: Integration test strategy (diff vs system ls under `LC_ALL=C TZ=UTC0`) documented in quickstart.md. Fixture directories defined. Contract defines exact behavioral parity assertion.
- [x] **Modular Architecture**: 8 source files map to 8 discrete module responsibilities. `t_col_widths` is local to `print_output.c`. `t_sort_cfg` is a function pointer — no cross-module state leakage.
- [x] **Correctness Over Performance**: Data model documents all edge cases: `getpwuid`/`getgrgid` NULL fallback, `readlink()` failure, `lstat()` failure, future timestamps, empty directory `total 0`, device file `major, minor` in size field.
- [x] **Explicit Error Handling**: Error contract in cli-schema.md specifies exact behavior for 6 error scenarios with stderr message format, exit status, and continuation behavior.

> ⚠️ **Spec amendment needed**: FR-013c states "512-byte units" but research (R-002) confirms GNU ls defaults to 1024-byte units. Implementation will use 1024-byte for behavioral parity. FR-013c should be amended in the next spec update.

_Reference: `.specify/memory/constitution.md` for detailed principle definitions_

## Project Structure

### Documentation (this feature)

```text
specs/001-core-ls-options/
├── plan.md              # This file (/speckit.plan command output)
├── research.md          # Phase 0 output (/speckit.plan command)
├── data-model.md        # Phase 1 output (/speckit.plan command)
├── quickstart.md        # Phase 1 output (/speckit.plan command)
├── contracts/           # Phase 1 output (/speckit.plan command)
└── tasks.md             # Phase 2 output (/speckit.tasks command - NOT created by /speckit.plan)
```

### Source Code (repository root)

```text
ft_ls/
├── Makefile                   # Top-level: builds ft_ls + delegates to libft/Makefile
├── include/
│   └── ft_ls.h                # Shared structs, enums, function prototypes
├── src/
│   ├── main.c                 # Entry point: parse args, dispatch listing
│   ├── parse_options.c        # Option parsing (-l -R -a -t -r, combined flags)
│   ├── list_entries.c         # opendir/readdir/lstat loop, entry collection
│   ├── sort_entries.c         # strcmp / mtime sort, reverse modifier
│   ├── format_long.c          # -l field rendering: perms, uid/gid, time, size
│   ├── format_basic.c         # Single-column name output (non-long mode)
│   ├── print_output.c         # Column width calculation, total line, final write
│   ├── recurse.c              # -R traversal: queue subdirs, print headers
│   └── error.c                # perror/strerror wrappers, exit-on-malloc-fail
└── libft/
    ├── Makefile               # Builds libft.a
    ├── include/
    │   └── libft.h
    └── src/
        ├── ft_printf.c        # Formatted output (replaces printf family)
        └── ...                # Other libft utilities

tests/
├── integration/               # Shell scripts: ./ft_ls vs system ls comparison
│   ├── run_all.sh
│   ├── test_basic.sh
│   ├── test_long_format.sh
│   ├── test_hidden.sh
│   ├── test_recursive.sh
│   ├── test_sort_time.sh
│   ├── test_sort_reverse.sh
│   └── test_edge_cases.sh
└── fixtures/                  # Controlled directory trees for deterministic tests
    ├── empty_dir/
    ├── mixed_types/           # regular, dir, symlink, special files
    └── deep_tree/
```

**Structure Decision**: Single-project layout (Option 1). Modules map 1-to-1 with the five constitutional module boundaries. libft is an independent sub-library with its own Makefile per FR-040.

## Complexity Tracking

> **Fill ONLY if Constitution Check has violations that must be justified**

_No violations. Section not applicable._
