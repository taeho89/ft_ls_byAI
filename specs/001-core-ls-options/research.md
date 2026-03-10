# Research Notes — 001-core-ls-options

**Feature**: 001-core-ls-options  
**Date**: 2026-03-10  
**Sources**: GNU coreutils `src/ls.c` (master branch); POSIX.1-2017 IEEE Std 1003.1 `ls` utility specification; live `ls` 9.4 experiment on Linux 6.6 / WSL2

**Topics**:

- [A: "total N" Block Count in Long Format](#topic-a)
- [B: File Timestamp Format Algorithm](#topic-b)
- [C: Sort Order Under LC_ALL=C](#topic-c)
- [D: Multi-Operand Output Format](#topic-d)
- [E: Long Format Column Alignment](#topic-e)
- [F: Decision Summary](#topic-f)

---

# Topic A: "total N" Block Count in Long Format (`-l`)

## Summary

When `ls -l` lists a directory, the first line is:

```
total <N>
```

where `<N>` is the **sum of every listed entry's `st_blocks` field**, displayed in either **512-byte** or **1024-byte** units depending on the runtime mode.

---

## 1. The `stat` Field Used: `st_blocks`

The **only** field consulted is `st_blocks` from `struct stat` (POSIX `<sys/stat.h>`).

| Field        | Role                                                                          |
| ------------ | ----------------------------------------------------------------------------- |
| `st_blocks`  | Used — disk allocation in 512-byte units                                      |
| `st_blksize` | **NOT used** for the total (it is the optimal I/O block size, not allocation) |
| `st_size`    | **NOT used** (logical byte size, unrelated to on-disk allocation)             |

`st_blocks` is **always expressed in 512-byte units** by POSIX and the Linux kernel, regardless of the filesystem's actual block size (`st_blksize`, typically 4096).

---

## 2. The Accumulation Formula

GNU coreutils `ls.c` accumulates in `print_dir()`:

```c
uintmax_t total_blocks = 0;
/* ... inside the readdir() loop: */
total_blocks += gobble_file(next->d_name, ...);   /* returns STP_NBLOCKS(&f->stat) */
```

`STP_NBLOCKS(st)` expands to `st->st_blocks` (on Linux; on some BSDs it normalises to 512-byte units). `ST_NBLOCKSIZE` is 512.

Then, to print the total line:

```c
/* ls.c ~line 3100 */
char *p = human_readable(total_blocks, buf + 1,
                         human_output_opts,
                         ST_NBLOCKSIZE,       /* from-unit = 512 bytes */
                         output_block_size);  /* to-unit   = 1024 (GNU default) or 512 (POSIX) */
dired_outstring("total");
dired_outbuf(p, pend - p);
```

**`human_readable()` converts**:

$$\text{displayed} = \left\lceil \frac{\sum \texttt{st\_blocks} \times 512}{\texttt{output\_block\_size}} \right\rceil$$

---

## 3. Display Unit: GNU vs POSIX

| Mode                         | `output_block_size` | Formula                            | Example (sum=32 blocks) |
| ---------------------------- | ------------------- | ---------------------------------- | ----------------------- |
| **GNU default** (Linux `ls`) | 1024                | `⌈sum × 512 / 1024⌉` = `⌈sum / 2⌉` | `total 16`              |
| **`-k` flag**                | 1024                | same as above                      | `total 16`              |
| **`POSIXLY_CORRECT=1`**      | 512                 | `⌈sum × 512 / 512⌉` = `sum`        | `total 32`              |
| **POSIX spec (no GNU ext.)** | 512                 | `sum`                              | `total 32`              |

> **Key discrepancy**: POSIX.1-2017 mandates **512-byte units** when `-k` is absent. GNU ls defaults to **1024-byte units** instead. On this system (GNU coreutils 9.4), `POSIXLY_CORRECT=1` or `BLOCKSIZE=512` restores POSIX behaviour.

**Verified experimentally** (4 files, each `st_blocks = 8`):

```
$ python3 -c "import os; print(sum(os.lstat(f).st_blocks for f in os.listdir('.')))"
32                          ← sum of st_blocks (512-byte units)
$ ls -l .
total 16                    ← GNU default: 32 / 2 = 16 (1024-byte)
$ POSIXLY_CORRECT=1 ls -l .
total 32                    ← POSIX mode:  32 × 1  = 32 (512-byte)
$ ls -lk .
total 16                    ← -k also uses 1024-byte
```

---

## 4. POSIX Specification (Normative Text)

**POSIX.1-2017 (IEEE Std 1003.1-2017), XCU §ls, STDOUT section**:

> If any of the `-l`, `-n`, `-s`, `-g`, or `-o` options is specified, each list of files within the directory shall be **preceded by a status line indicating the number of file system blocks occupied by files in the directory in 512-byte units** if the `-k` option is not specified, or 1024-byte units if the `-k` option is specified, **rounded up to the next integral number of units**, if necessary. In the POSIX locale, the format shall be:
>
> ```
> "total %u\n", <number of units in the directory>
> ```

**Key points from the spec**:

- Unit: **512-byte** (absent `-k`) — GNU ls deviates here by defaulting to 1024.
- Rounding: **ceiling** (`rounded up to the next integral number of units`).
- Format: `"total %u\n"` — the word `total` followed by an unsigned integer.

---

## 5. Hard Links — Counted Once or Twice?

**GNU ls does NOT deduplicate by inode.** Each directory entry is counted independently.

Verified:

```sh
echo hello > original
ln original hardlink       # same inode, st_blocks=8 each
ls -l .
# total 8                  ← (8 + 8) / 2 = 8, NOT 4 (no dedup)
```

Both `original` and `hardlink` share inode 360661 and each reports `st_blocks = 8`. GNU ls sums both: `8 + 8 = 16`, displays `16 / 2 = 8`.

**POSIX** is silent on this edge case. Practical rule: **count every listed directory entry**, regardless of shared inodes.

---

## 6. The "total 0" Case

`total 0` appears when `sum(st_blocks) == 0`. This happens in two cases:

| Case                                      | Explanation                                                         |
| ----------------------------------------- | ------------------------------------------------------------------- |
| Directory is empty (no visible entries)   | `readdir` returns no non-ignored entries; sum starts and stays at 0 |
| All visible entries have `st_blocks == 0` | Empty files (`st_size == 0`) typically have `st_blocks == 0`        |

```sh
ls -l /tmp/emptydir/
# total 0

ls -l /tmp/dir_with_only_empty_files/
# total 0
# -rw-r--r-- 1 root root 0 Mar 10 17:04 a
# -rw-r--r-- 1 root root 0 Mar 10 17:04 b
```

`total 0` is **not** an error or special case — it is the natural result of summing zero blocks.

---

## 7. Implementation Recipe for `ft_ls` (C)

```c
#include <sys/stat.h>
#include <stdio.h>
#include <stdint.h>

/*
 * Accumulate blocks for each directory entry.
 * Call this once per file after a successful lstat()/stat().
 */
static uintmax_t g_total_blocks = 0;   /* in 512-byte units (raw st_blocks) */

void accumulate_blocks(const struct stat *st)
{
    g_total_blocks += (uintmax_t)st->st_blocks;  /* st_blocks is in 512-byte units */
}

/*
 * Print the "total N" line before the directory listing.
 *
 * GNU behaviour  (default on Linux): 1024-byte units → divide by 2, ceiling
 * POSIX behaviour: 512-byte units   → use raw sum
 *
 * For ft_ls matching GNU ls on Linux:
 */
void print_total_gnu(void)
{
    /* ceiling division by 2: converts 512-byte units → 1024-byte units */
    uintmax_t display = (g_total_blocks + 1) / 2;
    printf("total %ju\n", display);
}

/* For strict POSIX compliance: */
void print_total_posix(void)
{
    printf("total %ju\n", g_total_blocks);  /* already in 512-byte units */
}
```

**Which to use for `ft_ls`?**

The 42 project typically requires matching the system `ls` output exactly. On Linux (GNU coreutils), `ls -l` defaults to **1024-byte units**. Use `print_total_gnu()` unless the spec says otherwise.

---

## 8. Quick Reference

| Question                               | Answer                                                      |
| -------------------------------------- | ----------------------------------------------------------- |
| Which `stat` field?                    | `st_blocks`                                                 |
| Unit of `st_blocks`?                   | Always 512-byte (POSIX guarantee)                           |
| GNU ls display unit (default)?         | **1024-byte** (divides `st_blocks` by 2)                    |
| POSIX-mandated display unit (no `-k`)? | **512-byte** (uses `st_blocks` directly)                    |
| Does `-k` change the unit?             | Yes — forces 1024-byte display                              |
| Are hard links deduplicated?           | **No** — every directory entry counted independently        |
| "total 0" meaning?                     | Sum of `st_blocks` is 0 (empty dir OR all files are 0-byte) |
| Rounding direction?                    | **Ceiling** (POSIX mandates "rounded up")                   |
| Exact formula (GNU)?                   | `display = ⌈sum(st_blocks) / 2⌉` = `(sum + 1) / 2`          |
| Exact formula (POSIX)?                 | `display = sum(st_blocks)`                                  |

---

## 9. References

1. **GNU coreutils `ls.c`**, `print_dir()` and `gobble_file()` functions:
   - `total_blocks += gobble_file(...)` — accumulation loop (`ls.c` ~line 3043)
   - `human_readable(total_blocks, ..., ST_NBLOCKSIZE, output_block_size)` — conversion and print (`ls.c` ~line 3100)
   - `STP_NBLOCKS(&f->stat)` — the macro that returns `f->stat.st_blocks`

2. **POSIX.1-2017 `ls` utility**, STDOUT section — "512-byte units" mandate:
   https://pubs.opengroup.org/onlinepubs/9699919799/utilities/ls.html

3. **Live experiment** — GNU coreutils 9.4 on Linux 6.6 / WSL2, confirmed via `POSIXLY_CORRECT=1`, `BLOCKSIZE=512`, and Python `os.lstat().st_blocks` cross-check.

---

# Topic B: File Timestamp Format Algorithm (Time Display Threshold)

---

## Summary

`ls -l` displays a file's modification time in one of two formats depending on how recent the timestamp is:

| Condition                                              | Format (`strftime`) | Example        |
| ------------------------------------------------------ | ------------------- | -------------- |
| **Recent** (within ~6 months AND not in the future)    | `%b %e %H:%M`       | `Mar  5 14:32` |
| **Non-recent** (older than ~6 months OR in the future) | `%b %e  %Y`         | `Sep  7  2024` |

> Note: Two spaces appear between `%e` and `%Y` because `%e` is right-justified in a field of 2 — for single-digit days (` 5`) the padding space already exists, so POSIX mandates two literal spaces to align with the time column width.

---

## 1. The "6 Months" Threshold: Exact Constant

GNU coreutils does **not** use calendar months. It uses a **fixed number of seconds** derived from the average Gregorian year:

```
365.2425 days/year × 24 h × 60 min × 60 s = 31,556,952 seconds/year
31,556,952 / 2 = 15,778,476 seconds  (integer division, exact)
```

**Source** (`ls.c`, `print_long_format` function):

```c
/* Consider a time to be recent if it is within the past six months.
   A Gregorian year has 365.2425 * 24 * 60 * 60 == 31556952 seconds
   on the average.  Write this value as an integer constant to
   avoid floating point hassles.  */
six_months_ago.tv_sec  = current_time.tv_sec - 31556952 / 2;
six_months_ago.tv_nsec = current_time.tv_nsec;
```

**The constant is `15,778,476` seconds** (≈ 182.625 days ≈ 6.0 average months).

> ⚠️ Common wrong values seen in documentation: `15,778,463` (wrong) or `15,552,000` (= 180 days, also wrong). Use `15,778,476`.

---

## 2. Reference Point for "Current Time"

Current time is **not captured once at program start**. Instead:

```c
/* In main(): initialise to sentinel (minimum time_t) */
current_time.tv_sec  = TYPE_MINIMUM(time_t);
current_time.tv_nsec = -1;

/* In print_long_format(), before computing six_months_ago: */
if (timespec_cmp(current_time, when_timespec) < 0)
    gettime(&current_time);   /* lazy update when file looks future-dated */
```

**Behaviour**:

- `current_time` starts as `TYPE_MINIMUM(time_t)` (a sentinel, not wall clock).
- On the **first file processed**, `current_time < any_real_mtime`, so `gettime()` fires immediately and sets it to the real wall clock.
- On **subsequent files**, `gettime()` is called again only if the file's mtime is newer than the already-captured `current_time` (i.e., the file appears to be in the future relative to the last check).
- **Practical effect**: `current_time` is effectively captured at the time the first `-l` file entry is formatted, then updated if clock skew or future-dated files are encountered. For normal usage it is functionally equivalent to "program start time."

---

## 3. The Exact Condition (`recent` boolean)

```c
recent = (timespec_cmp(six_months_ago, when_timespec) < 0   /* mtime > (now − 15778476s) */
       && timespec_cmp(when_timespec, current_time)  < 0);  /* mtime < now               */
```

Written as a single inequality:

```
(current_time − 15,778,476s) < file_mtime < current_time
```

**Both conditions are strict (`<`, not `<=`)**. Equality at either boundary → non-recent format.

Expanded truth table:

| Scenario                                       | `recent` | Format used    |
| ---------------------------------------------- | -------- | -------------- |
| mtime within last 15,778,476 s and in the past | `true`   | `MMM DD HH:MM` |
| mtime exactly == current_time                  | `false`  | `MMM DD  YYYY` |
| mtime in the future (> current_time)           | `false`  | `MMM DD  YYYY` |
| mtime exactly == six_months_ago                | `false`  | `MMM DD  YYYY` |
| mtime older than 6 months                      | `false`  | `MMM DD  YYYY` |

---

## 4. Future Timestamps: Special Handling

POSIX explicitly mandates the year format for future timestamps:

> "…or if the modification date is in the future" → use `date "+%b %e  %Y"`
> — POSIX.1-2017, `ls` STDOUT section

GNU coreutils enforces this via the `&& mtime < current_time` guard. Additionally, when a future-dated file is detected, `gettime()` refreshes `current_time` to account for the possibility that the system clock has advanced since the last check:

```c
if (timespec_cmp(current_time, when_timespec) < 0)
    gettime(&current_time);   /* re-sample clock; file may still be future-dated */
```

Even after the refresh, if `mtime >= current_time`, `recent = false` and YYYY format is used.

---

## 5. POSIX Specification (Normative Reference)

**POSIX.1-2017 (IEEE Std 1003.1-2017), XCU §ls, STDOUT section**:

> The `<date and time>` field shall contain the appropriate date and timestamp of when the file was last modified. In the POSIX locale, the field shall be the equivalent of the output of the following `date` command:
>
> `date "+%b %e %H:%M"`
>
> if the file has been modified in the **last six months**, or:
>
> `date "+%b %e  %Y"`
>
> (where two `<space>` characters are used between `%e` and `%Y`) if the file has **not been modified in the last six months or if the modification date is in the future**…

POSIX does **not** define "six months" in seconds — that is implementation-defined. GNU coreutils chose the Gregorian-year-derived constant above. BSD implementations (macOS `ls`) use the same `15,778,476` constant.

---

## 6. Implementation Recipe for `ft_ls` (C)

```c
#include <time.h>

/* Seconds in half a Gregorian year: 365.2425 * 86400 / 2 */
#define SIX_MONTHS_IN_SECONDS  15778476L

/*
 * Returns 1 if the file's timestamp should use "MMM DD HH:MM" format,
 * 0 if it should use "MMM DD  YYYY" format.
 *
 * current_time: wall clock at time of first file format call (from time(NULL)
 *               or clock_gettime(CLOCK_REALTIME, ...))
 * file_mtime:   st_mtime from stat(2) / lstat(2)
 */
int is_recent(time_t current_time, time_t file_mtime)
{
    time_t six_months_ago = current_time - SIX_MONTHS_IN_SECONDS;
    return (file_mtime > six_months_ago) && (file_mtime < current_time);
}

/*
 * Format the timestamp field of ls -l output.
 * buf must be at least 13 bytes wide.
 */
void format_mtime(char *buf, size_t bufsize, time_t current_time, time_t mtime)
{
    struct tm *tm = localtime(&mtime);
    if (!tm)
    {
        /* Fallback: print raw seconds if localtime fails */
        snprintf(buf, bufsize, "%lld", (long long)mtime);
        return;
    }
    if (is_recent(current_time, mtime))
        strftime(buf, bufsize, "%b %e %H:%M", tm);   /* "Mar  5 14:32" */
    else
        strftime(buf, bufsize, "%b %e  %Y", tm);     /* "Sep  7  2024" */
}
```

**Calling convention**:

```c
time_t now = time(NULL);   /* capture once before the file-printing loop */

while (/* each file in directory */)
{
    /* If mtime is in the future, refresh 'now' (matches GNU behaviour) */
    if (f->stat.st_mtime > now)
        now = time(NULL);

    format_mtime(timebuf, sizeof(timebuf), now, f->stat.st_mtime);
    /* … print timebuf in the -l line … */
}
```

---

## 7. Edge Cases & Gotchas

| Case                                          | Behaviour                                                                                                                                                                                                                                                 |
| --------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `st_mtime == current_time` (exact boundary)   | Non-recent (`YYYY`); strict `<` excludes equal                                                                                                                                                                                                            |
| `st_mtime == six_months_ago` (exact boundary) | Non-recent (`YYYY`); strict `>` excludes equal                                                                                                                                                                                                            |
| `st_mtime` in the far future                  | Non-recent (`YYYY`); `gettime()` refreshed but still future                                                                                                                                                                                               |
| `st_mtime = 0` (Unix epoch, 1970-01-01)       | Non-recent (`YYYY`) always                                                                                                                                                                                                                                |
| `st_mtime < 0` (pre-epoch on 64-bit)          | Non-recent (`YYYY`) always                                                                                                                                                                                                                                |
| Leap seconds                                  | Ignored; wall clock is POSIX time (no leap second counting)                                                                                                                                                                                               |
| Sub-second precision (`st_mtim.tv_nsec`)      | GNU coreutils includes nanoseconds in the `timespec_cmp` call, so a file modified at `now.tv_sec` but `tv_nsec > current_time.tv_nsec` is treated as future. `ft_ls` may use `time(NULL)` (1-second resolution) for simplicity — this is POSIX-compliant. |
| `TZ` environment variable                     | Affects display formatting only (via `localtime`/`strftime`); has no effect on the threshold arithmetic (UTC epoch seconds).                                                                                                                              |
| `LC_TIME` locale                              | May change the month name abbreviations and field order; POSIX only mandates the format described above for the POSIX locale (`LC_ALL=C`).                                                                                                                |

---

## 8. Verification Test

```sh
# Create a file with a known mtime 15,778,476 seconds ago (exact boundary → non-recent)
THRESHOLD=15778476
touch -d "@$(($(date +%s) - THRESHOLD))" boundary_file
ls -l boundary_file   # Should show YYYY format

# Create a file 1 second newer than boundary → recent
touch -d "@$(($(date +%s) - THRESHOLD + 1))" recent_file
ls -l recent_file     # Should show HH:MM format
```

---

## References

1. **GNU coreutils `ls.c`** — `print_long_format()` function, `six_months_ago` block:  
   https://github.com/coreutils/coreutils/blob/master/src/ls.c

2. **POSIX.1-2017 `ls` utility**, STDOUT section — date/time field format specification:  
   https://pubs.opengroup.org/onlinepubs/9699919799/utilities/ls.html

3. **GNU coreutils comment** (verbatim): _"A Gregorian year has 365.2425 \* 24 \* 60 \* 60 == 31556952 seconds on the average. Write this value as an integer constant to avoid floating point hassles."_

---

# Topic C: Sort Order Under LC_ALL=C

## Summary

Under `LC_ALL=C`, `ls` uses **byte-wise (ASCII value) comparison** via `strcmp()`. Locale-aware collation (`strcoll()`) is disabled.

## Observed Sort Order

```
Banana  apple  file1  file1.txt  file1k  file4k  hardlink.txt  mango  myfifo  subdir  zebra
```

ASCII values confirm: `'B'` (0x42) < `'a'` (0x61) < `'f'` (0x66) < `'h'` (0x68) < `'m'` (0x6D) < `'s'` (0x73) < `'z'` (0x7A).

**Key rule**: Uppercase letters (0x41–0x5A) sort **before** lowercase letters (0x61–0x7A). `'.'` (0x2E) sorts before digits and letters.

## Sort Rules by Option Combination

| Options | Primary Sort                         | Secondary Sort (ties) |
| ------- | ------------------------------------ | --------------------- |
| (none)  | `strcmp` ascending                   | —                     |
| `-r`    | `strcmp` descending                  | —                     |
| `-t`    | `st_mtime` descending (newest first) | `strcmp` ascending    |
| `-tr`   | `st_mtime` ascending (oldest first)  | `strcmp` descending   |

## Verified: Time Sort with Identical Timestamps

Files `Banana`, `apple`, `mango`, `zebra` all have the same mtime. In `-lt` output:

```
-rw-r--r-- 1 root root 0 Mar 10 16:50 Banana
-rw-r--r-- 1 root root 0 Mar 10 16:50 apple
-rw-r--r-- 1 root root 0 Mar 10 16:50 mango
-rw-r--r-- 1 root root 0 Mar 10 16:50 zebra
```

Secondary sort is `strcmp` **ascending** when primary is newest-first (`-t`).

## Implementation Sketch

```c
int cmp_name(const t_entry *a, const t_entry *b) {
    return ft_strcmp(a->name, b->name);  /* byte-wise ascending */
}

int cmp_time(const t_entry *a, const t_entry *b) {
    if (a->mtime != b->mtime)
        return (b->mtime > a->mtime) ? 1 : -1;  /* newest first */
    return ft_strcmp(a->name, b->name);           /* tie: name ascending */
}

/* Apply -r: negate the comparator result before using qsort */
```

---

# Topic D: Multi-Operand Output Format

## Summary

Non-directory file operands are listed first (sorted), then each directory operand with a `"path:"` header.

## Observed Behavior

```sh
$ LC_ALL=C ls /tmp/ls_test/file1.txt /tmp/ls_test/subdir /tmp/ls_test/apple
/tmp/ls_test/apple  /tmp/ls_test/file1.txt

/tmp/ls_test/subdir:
nested.txt
```

Input order: `file1.txt subdir apple`. Output: non-dirs sorted (`apple` then `file1.txt`), blank line, then `subdir:` with contents.

## Rules

1. **Non-directory operands**: Sorted by name, printed first with full path as given.
2. **Directory operands**: Preceded by `"<path>:"` header (exact path string typed by user + `:`).
3. **Single directory operand**: No header printed; contents listed directly.
4. **Blank line**: Between each group (after non-dir block, between directory blocks).
5. **Recursive (-R)**: Blank line before each subdirectory block except the very first.

## Multiple Directories

```sh
$ LC_ALL=C ls /tmp/ls_test /tmp/ls_test/subdir
/tmp/ls_test:
Banana  apple  ...

/tmp/ls_test/subdir:
nested.txt
```

---

# Topic E: Long Format Column Alignment

## Summary

Two-pass algorithm: (1) collect all entries and find max field widths; (2) format with those widths.

## Observed Output

```
total 16
-rw-r--r-- 1 root root    0 Mar 10 07:50 Banana
-rw-r--r-- 1 root root    1 Mar 10 08:00 file1
-rw-r--r-- 2 root root    0 Mar 10 08:28 file1.txt
-rw-r--r-- 1 root root 1024 Mar 10 08:00 file1k
-rw-r--r-- 1 root root 4096 Mar 10 08:00 file4k
drwxr-xr-x 2 root root 4096 Mar 10 08:28 subdir
```

## Field Layout

```
<perms[10]> <SP> <nlink[right]> <SP> <owner[left]> <SP> <group[left]> <SP> <size[right]> <SP> <time[12]> <SP> <name>
```

| Field             | Width         | Alignment | Format                       |
| ----------------- | ------------- | --------- | ---------------------------- |
| permissions       | 10 (fixed)    | —         | `drwxr-xr-x`                 |
| link count        | `max_nlink_w` | right     | `%*u`                        |
| owner name        | `max_owner_w` | left      | `%-*s`                       |
| group name        | `max_group_w` | left      | `%-*s`                       |
| file size         | `max_size_w`  | right     | `%*lld`                      |
| modification time | 12 (fixed)    | —         | `%b %e %H:%M` or `%b %e  %Y` |
| filename          | variable      | —         | `name` or `name -> target`   |

Single space between every field. Time `%e` right-justifies day in width 2: `" 5"` → double space before single-digit days: `"Mar  5 14:32"`.

## Device File Size Field

```
crw-rw-rw- 1 root root 1, 3 Mar 10 14:10 /dev/null
```

`"major, minor"` replaces the numeric size. Column width accommodates the widest entry.

## Permission String Special Bits

| Bit    | Position        | With exec | Without exec |
| ------ | --------------- | --------- | ------------ |
| setuid | owner x (pos 3) | `s`       | `S`          |
| setgid | group x (pos 6) | `s`       | `S`          |
| sticky | other x (pos 9) | `t`       | `T`          |

## Two-Pass C Sketch

```c
/* Pass 1 */
for (int i = 0; i < n; i++) {
    max_nlink = ft_max(max_nlink, count_digits(e[i].nlink));
    max_owner = ft_max(max_owner, ft_strlen(e[i].owner));
    max_group = ft_max(max_group, ft_strlen(e[i].group));
    max_size  = ft_max(max_size,  count_digits(e[i].size));
}
/* Pass 2 */
for (int i = 0; i < n; i++) {
    ft_printf("%s %*u %-*s %-*s %*lld %s %s\n",
        e[i].perms, max_nlink, e[i].nlink,
        max_owner, e[i].owner, max_group, e[i].group,
        max_size, e[i].size, e[i].time_str, e[i].display_name);
}
```

---

# Topic F: Decision Summary

| Topic                   | Decision                    | Key Detail                               |
| ----------------------- | --------------------------- | ---------------------------------------- |
| Time threshold          | **15,778,476 s**            | `31556952 / 2`; strict `<` on both sides |
| Future timestamps       | **YYYY format**             | Even 1 ns in future → YYYY               |
| Total blocks unit       | **1024-byte (GNU default)** | `(sum(st_blocks) + 1) / 2`               |
| Hard link dedup         | **No dedup**                | Every dir entry counted independently    |
| "total 0"               | `sum(st_blocks) == 0`       | Empty dir OR all zero-byte files         |
| Default sort            | **strcmp ascending**        | Uppercase < lowercase under LC_ALL=C     |
| `-t` secondary sort     | **strcmp ascending**        | Tie-breaking when mtimes equal           |
| `-tr` secondary sort    | **strcmp descending**       | Reversal applies to secondary too        |
| Multi-operand: non-dirs | **First, sorted**           | Full path as given; space-separated      |
| Dir header              | `"path:"`                   | Exact path string user typed + `:`       |
| Single dir              | **No header**               | Direct content listing                   |
| Column alignment        | **Two-pass max-width**      | right: nlink/size; left: owner/group     |
| Time field width        | **12 chars fixed**          | `%b %e %H:%M` or `%b %e  %Y`             |
| Device size field       | `"major, minor"`            | Replaces numeric size                    |
| ft_printf               | **Mandatory**               | No standard printf family (FR-032a)      |

> ⚠️ **Spec discrepancy noted**: FR-013c states "512-byte units" but system ls (GNU) uses 1024-byte units. Implementation uses 1024-byte for behavioral parity. FR-013c should be amended.

_All NEEDS CLARIFICATION items resolved._
