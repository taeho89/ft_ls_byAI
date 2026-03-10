# Data Model: Core ls Functionality

**Feature**: 001-core-ls-options  
**Date**: 2026-03-10  
**Source**: spec.md functional requirements + research.md findings

---

## Overview

The `ft_ls` data model consists of four primary entities that flow through the pipeline:

```
argv  →  [t_options]  →  [t_dir_ctx]  →  [t_entry[]]  →  formatted output
                              ↑
                         [t_sort_cfg]
```

---

## Entity: `t_options`

Represents parsed command-line flags. Created once at program start from `argv`.

```c
typedef struct s_options
{
    int show_all;        /* -a: show hidden files including . and .. */
    int long_format;     /* -l: long listing format */
    int recursive;       /* -R: recurse into subdirectories */
    int sort_by_time;    /* -t: sort by modification time (newest first) */
    int reverse_sort;    /* -r: reverse sort order */
}   t_options;
```

**Validation rules**:

- All fields are boolean (0 or 1); default is 0 (flag absent).
- Options may appear in any order and may be combined (e.g., `-la`, `-lt`, `-ltr`).
- Unknown options → error message to stderr, exit with non-zero status.

**State transitions**: Created by `parse_options()`, read-only thereafter.

---

## Entity: `t_entry`

Represents a single file system entry within a directory listing. Created per directory during `list_entries()`.

```c
typedef struct s_entry
{
    char            *name;          /* filename (not full path) */
    char            *display_name;  /* "name" or "name -> target" for symlinks */
    struct stat      stat;          /* lstat(2) result */
    char             perms[11];     /* "drwxr-xr-x\0" — 10 chars + NUL */
    char            *owner;         /* resolved from getpwuid(stat.st_uid); NULL → use numeric */
    char            *group;         /* resolved from getgrgid(stat.st_gid); NULL → use numeric */
    char             uid_str[16];   /* numeric fallback if owner == NULL */
    char             gid_str[16];   /* numeric fallback if group == NULL */
    char             time_str[16];  /* formatted mtime: "MMM DD HH:MM\0" or "MMM DD  YYYY\0" */
}   t_entry;
```

**Field derivation**:

| Field          | Source                           | Notes                                          |
| -------------- | -------------------------------- | ---------------------------------------------- |
| `name`         | `readdir()` → `d_name`           | Copied; freed on cleanup                       |
| `display_name` | `name` or `name -> readlink()`   | Allocated; freed on cleanup                    |
| `stat`         | `lstat(path/name)`               | Uses lstat to show link itself, not target     |
| `perms`        | `stat.st_mode` via bit-masking   | See permission string rules below              |
| `owner`        | `getpwuid(stat.st_uid)->pw_name` | NULL if getpwuid() fails                       |
| `group`        | `getgrgid(stat.st_gid)->gr_name` | NULL if getgrgid() fails                       |
| `uid_str`      | `stat.st_uid` → decimal string   | Used when `owner == NULL`                      |
| `gid_str`      | `stat.st_gid` → decimal string   | Used when `group == NULL`                      |
| `time_str`     | `stat.st_mtime` + `is_recent()`  | 12 chars: `"MMM DD HH:MM"` or `"MMM DD  YYYY"` |

**Permission string rules** (`perms[10]`):

- `perms[0]`: file type → `-` regular, `d` dir, `l` symlink, `b` block, `c` char, `p` FIFO, `s` socket
- `perms[1–3]`: owner r/w/x (setuid: `x`→`s`, no-x→`S`)
- `perms[4–6]`: group r/w/x (setgid: `x`→`s`, no-x→`S`)
- `perms[7–9]`: other r/w/x (sticky: `x`→`t`, no-x→`T`)

**Validation rules**:

- `name` MUST NOT be NULL.
- If `lstat()` fails, entry is skipped; error printed to stderr (FR-030).
- `owner`/`group` fallback to `uid_str`/`gid_str` when getpwuid/getgrgid returns NULL (FR-009).
- For symlinks: `readlink()` failure → display_name = name only (no arrow).

**Memory**: Each `t_entry` is heap-allocated. `name` and `display_name` are separately heap-allocated strings.

---

## Entity: `t_dir_ctx`

Represents a single directory being processed. Created once per directory operand (and per recursive subdirectory).

```c
typedef struct s_dir_ctx
{
    char        *path;          /* full path of directory */
    t_entry    **entries;       /* sorted array of t_entry pointers */
    int          count;         /* number of entries */
    int          capacity;      /* allocated capacity of entries array */
    blkcnt_t     total_blocks;  /* sum of stat.st_blocks for all entries (512-byte units) */
}   t_dir_ctx;
```

**Lifecycle**:

1. `opendir(path)` → iterate with `readdir()` → collect entries → `closedir()`
2. Filter: skip `"."` and `".."` unless `show_all` is set (FR-005, FR-006)
3. `lstat()` each entry → populate `t_entry`
4. Accumulate `total_blocks` from `stat.st_blocks`
5. Sort `entries` array per `t_options`
6. Print: total line (if `-l`), then each entry

**Validation rules**:

- `opendir()` failure → error to stderr, skip directory, set exit status > 0 (FR-027).
- `count` starts at 0; `entries` grows via `malloc`/`realloc`.
- If permission denied on a subdirectory during `-R`, error to stderr, continue (FR-017).

---

## Entity: `t_sort_cfg`

Encapsulates the sort comparator and direction. Derived from `t_options`; not separately allocated (computed inline).

```c
typedef int (*t_cmp_fn)(const void *, const void *);
```

| `t_options` state | Comparator used            | Direction                            |
| ----------------- | -------------------------- | ------------------------------------ |
| default           | `cmp_name` (strcmp)        | ascending                            |
| `-r`              | `cmp_name` (strcmp)        | descending                           |
| `-t`              | `cmp_time` then `cmp_name` | newest first; name ascending on tie  |
| `-tr`             | `cmp_time` then `cmp_name` | oldest first; name descending on tie |

`-r` is applied by negating the comparator return value (single point of reversal).

---

## Entity: `t_col_widths`

Column widths computed during Pass 1 of long-format output. Local to `print_long_format()`.

```c
typedef struct s_col_widths
{
    int nlink_w;   /* max digits in link count across all entries */
    int owner_w;   /* max strlen of owner name (or uid_str) */
    int group_w;   /* max strlen of group name (or gid_str) */
    int size_w;    /* max digits in file size (or len of "major, minor" for devices) */
}   t_col_widths;
```

**Computation**: Scan all `t_entry` in the current directory; take the maximum for each field.

---

## State Machine: Program Flow

```
START
  │
  ▼
parse_options(argc, argv)  →  t_options + operand list
  │
  ▼
For each operand:
  ├─ is_file? → print file info (lstat, format single entry)
  └─ is_dir?  → process_dir(path, t_options)
                    │
                    ▼
               open directory
               readdir loop → collect t_entry[]
               sort entries (qsort with t_sort_cfg)
               if -l: compute t_col_widths (pass 1)
               print total line (if -l)
               print entries (pass 2)
               if -R: recurse into subdirs
  │
  ▼
EXIT (status 0 if no errors, >0 if any error occurred)
```

---

## Key Constraints

| Rule                                                                     | Source                        |
| ------------------------------------------------------------------------ | ----------------------------- |
| `lstat()` for all entries (not `stat()`)                                 | FR-012: show link, not target |
| `readlink()` only for symlinks in `-l` mode                              | FR-012                        |
| `getpwuid()`/`getgrgid()` may fail → numeric fallback                    | FR-009, Clarification session |
| `total_blocks` uses `st_blocks` (512-byte), displayed in 1024-byte units | Research R-002                |
| Time threshold: 15,778,476 seconds                                       | Research R-001                |
| No `printf` family — only `ft_printf`                                    | FR-032a                       |
| All errors to fd 2 (stderr)                                              | FR-025                        |
| malloc failure → error + `exit(1)`                                       | FR-029                        |

---

## Allocation & Cleanup

All heap memory follows a clear owner model:

- `t_dir_ctx.path` — allocated by caller; freed by `free_dir_ctx()`
- `t_dir_ctx.entries` — array allocated in `list_entries()`; freed by `free_dir_ctx()`
- `t_entry.name` — strdup'd from `d_name`; freed by `free_entry()`
- `t_entry.display_name` — allocated in `format_entry()`; freed by `free_entry()`
- `t_entry.owner` / `.group` — pointers from `getpwuid`/`getgrgid` (static storage — do NOT free)

> Note: `getpwuid()` and `getgrgid()` return pointers to static/thread-local storage. Copy the strings if needed beyond the immediate use (especially before next `getpwuid`/`getgrgid` call).
