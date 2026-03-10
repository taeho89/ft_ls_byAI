# CLI Contract: ft_ls

**Type**: Command-line interface schema  
**Feature**: 001-core-ls-options  
**Date**: 2026-03-10  
**Standard**: POSIX.1-2024 / IEEE Std 1003.1, `ls` utility (subset)

---

## Command Synopsis

```
ft_ls [-aAlRrt] [file ...]
```

### Formal Grammar

```ebnf
invocation    ::= "ft_ls" option* operand*
option        ::= "-" flag+
flag          ::= "a" | "l" | "R" | "r" | "t"
operand       ::= <filesystem path>
```

Options may appear in any order and may be combined in any grouping:

- `ft_ls -l -a -t` (separate)
- `ft_ls -lat` (combined)
- `ft_ls -la -t` (mixed)

---

## Options

| Flag | Long name   | Description                                                         | POSIX ref |
| ---- | ----------- | ------------------------------------------------------------------- | --------- |
| `-a` | show-all    | Include entries whose names begin with `.` (including `.` and `..`) | §ls -a    |
| `-l` | long-format | Use long listing format with metadata columns                       | §ls -l    |
| `-R` | recursive   | List subdirectory contents recursively                              | §ls -R    |
| `-r` | reverse     | Reverse the order of sort (applies to any sort key)                 | §ls -r    |
| `-t` | time-sort   | Sort by modification time, newest first; break ties by name         | §ls -t    |

**Option combination rules**:

- `-t` and default (name) sort are mutually exclusive; last one wins (but since only one sort key is supported, `-t` always overrides default when present).
- `-r` reverses whatever sort is active.
- `-l` and `-R` are orthogonal; `-lR` is valid.
- Unrecognized option flags → error to stderr, exit status 2.

---

## Operands

| #   | Type   | Description                                            |
| --- | ------ | ------------------------------------------------------ |
| 0   | (none) | List current working directory                         |
| 1+  | file   | List named files; for directories, list their contents |

**Operand processing rules**:

1. Non-directory file operands listed first (sorted alphabetically).
2. Directory operands listed after file operands, each with a `"path:"` header.
3. Single directory operand: no header printed.
4. Operand not found or permission denied → error to stderr; continue with remaining operands.

---

## Output Contract

### Basic Format (no `-l`)

```
<name>\n
```

One filename per line. Sorted alphabetically (byte-wise strcmp under LC_ALL=C).

Hidden files (`.` prefix) are excluded unless `-a` is specified.

### Long Format (`-l`)

```
total <N>\n
<type><perms> <nlink> <owner> <group> <size> <mtime> <name>\n
```

**total line**:

- `N` = sum of `st_blocks` for all listed entries, divided by 2 (1024-byte units, GNU default).
- `total 0` for empty directories or all-zero-block entries.

**Per-entry fields** (space-separated):

| Field             | Width         | Format                              | Example        |
| ----------------- | ------------- | ----------------------------------- | -------------- |
| type+permissions  | 10 fixed      | `[type][rwx]{9}`                    | `drwxr-xr-x`   |
| link count        | right-aligned | decimal, max-width padded           | `  2`          |
| owner name        | left-aligned  | name or numeric UID                 | `root`         |
| group name        | left-aligned  | name or numeric GID                 | `root`         |
| size (bytes)      | right-aligned | decimal, max-width padded           | ` 4096`        |
| modification time | 12 fixed      | `MMM DD HH:MM` or `MMM DD  YYYY`    | `Mar  5 14:32` |
| name              | variable      | filename; symlink: `name -> target` | `link -> /etc` |

**Column widths**: dynamically computed per-directory (two-pass: scan all entries → find max widths → format).

**File type characters**:

| Character | File type              |
| --------- | ---------------------- |
| `-`       | Regular file           |
| `d`       | Directory              |
| `l`       | Symbolic link          |
| `b`       | Block special file     |
| `c`       | Character special file |
| `p`       | FIFO (named pipe)      |
| `s`       | Socket                 |

**Special file size field**: For `b` and `c` type files, the size field is replaced by `"major, minor"`.

**Time format threshold**: `(mtime > now - 15778476) && (mtime < now)` → `HH:MM`; otherwise → `YYYY`.

### Multi-Operand Output

```
# File operands first (sorted):
<operand1>  <operand2>\n
\n
# Then each directory operand:
<dir1_path>:\n
<dir1 contents>\n
\n
<dir2_path>:\n
<dir2 contents>\n
```

### Recursive Output (`-R`)

```
<dir_path>:\n
<dir contents>\n
\n
<subdir_path>:\n
<subdir contents>\n
```

Blank line before each subdirectory block (except the very first).

---

## Error Contract

### Error Message Format

```
ft_ls: <path>: <system error string>\n
```

Written to **stderr** (file descriptor 2). Uses `perror()` or `strerror(errno)`.

### Error Scenarios

| Scenario                      | Stderr message                           | Exit status | Continue?        |
| ----------------------------- | ---------------------------------------- | ----------- | ---------------- |
| File/dir not found            | `ft_ls: path: No such file or directory` | > 0         | Yes              |
| Permission denied (directory) | `ft_ls: path: Permission denied`         | > 0         | Yes              |
| Permission denied (recursive) | `ft_ls: path: Permission denied`         | > 0         | Yes, skip subdir |
| `stat()`/`lstat()` failure    | `ft_ls: path: <strerror>`                | > 0         | Yes              |
| Memory allocation failure     | `ft_ls: malloc: <strerror>`              | > 0         | No (exit)        |
| Unrecognized option           | `ft_ls: illegal option -- X`             | 2           | No (exit)        |

---

## Exit Status Contract

| Status | Meaning                                                                       |
| ------ | ----------------------------------------------------------------------------- |
| `0`    | All operations completed successfully                                         |
| `1`    | At least one error occurred (file not found, permission denied, stat failure) |
| `2`    | Usage error (unrecognized option)                                             |

---

## Environment Variables

| Variable   | Effect                                                                     |
| ---------- | -------------------------------------------------------------------------- |
| `LC_ALL=C` | Forces byte-wise sort order (ASCII); recommended for test reproducibility  |
| `TZ=UTC0`  | Forces UTC timezone for time display; recommended for test reproducibility |

ft_ls does not read or modify these directly; they affect `localtime()`, `strftime()`, and `strcmp()` behavior inherited from the C library.

---

## Behavioral Parity Guarantee

ft_ls output MUST match system `ls` output under:

```sh
LC_ALL=C TZ=UTC0 ls [options] [operands]
```

for all supported option combinations listed in this contract, for all file types (regular, directory, symlink, FIFO, block, character, socket), on POSIX-compliant filesystems.

**Test harness**:

```sh
diff <(LC_ALL=C TZ=UTC0 ./ft_ls [opts] [path]) \
     <(LC_ALL=C TZ=UTC0 ls      [opts] [path])
```
