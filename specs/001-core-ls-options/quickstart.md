# Quickstart: ft_ls

**Feature**: 001-core-ls-options  
**Date**: 2026-03-10

---

## Prerequisites

- GCC or Clang (C99 support)
- GNU Make
- POSIX-compliant Linux/Unix system
- libft source available in `libft/` subdirectory

---

## Repository Layout

```
ft_ls/
├── Makefile          ← top-level build entry point
├── include/
│   └── ft_ls.h       ← shared types and function prototypes
├── src/
│   ├── main.c
│   ├── parse_options.c
│   ├── list_entries.c
│   ├── sort_entries.c
│   ├── format_long.c
│   ├── format_basic.c
│   ├── print_output.c
│   ├── recurse.c
│   └── error.c
├── libft/
│   ├── Makefile
│   ├── include/libft.h
│   └── src/
└── tests/
    ├── integration/
    └── fixtures/
```

---

## Build

```sh
# Build everything (ft_ls executable + libft.a)
make

# Rebuild from scratch
make re

# Remove object files only
make clean

# Remove object files and executable
make fclean
```

The `Makefile` uses automatic dependency tracking (`.d` files) — **only changed files are recompiled** on subsequent `make` invocations (no-relink guarantee, FR-038).

---

## Run

```sh
# List current directory
./ft_ls

# List specific directory
./ft_ls /tmp

# Long format + hidden files
./ft_ls -la /tmp

# Recursive listing, sorted by time, reversed
./ft_ls -Rtr /var/log

# Multiple operands
./ft_ls file.txt /tmp /etc
```

---

## Test

Tests verify behavioral parity with system `ls` under controlled environment:

```sh
# Run all integration tests
LC_ALL=C TZ=UTC0 bash tests/integration/run_all.sh

# Run a specific test suite
LC_ALL=C TZ=UTC0 bash tests/integration/test_long_format.sh

# Quick sanity check (diff against system ls)
diff <(LC_ALL=C TZ=UTC0 ./ft_ls -la /tmp) \
     <(LC_ALL=C TZ=UTC0 ls -la /tmp)
```

**Environment controls** (required for reproducible tests):

- `LC_ALL=C` — byte-wise sort order, POSIX locale month names
- `TZ=UTC0` — UTC timezone for consistent time display

---

## Development Workflow

Per constitution Principle III (Test-First):

```
1. Write failing test in tests/integration/
2. Run test → confirm it fails
3. Implement minimal code in src/
4. make && run test → confirm it passes
5. Refactor if needed, re-run tests
```

---

## Makefile Targets Reference

| Target        | Action                                             |
| ------------- | -------------------------------------------------- |
| `make all`    | Build `ft_ls` executable (builds `libft.a` first)  |
| `make clean`  | Remove all `.o` object files                       |
| `make fclean` | Remove `.o` files + `ft_ls` executable + `libft.a` |
| `make re`     | `fclean` then `all`                                |

---

## Common Issues

| Problem                     | Solution                                                            |
| --------------------------- | ------------------------------------------------------------------- |
| `libft.a: No such file`     | Run `make` from root (not from `src/`)                              |
| Output differs from `ls`    | Check `LC_ALL=C TZ=UTC0` are set in test environment                |
| Linker errors for ft_printf | Ensure `libft/` is built and `-L libft -l ft` flags are in Makefile |
| Relinks every time          | Check `.d` dependency files are being generated and included        |
