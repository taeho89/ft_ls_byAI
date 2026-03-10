# Feature Specification: Core ls Functionality

**Feature Branch**: `001-core-ls-options`  
**Created**: 2026-03-10  
**Status**: Draft  
**Input**: User description: "Implement core ls functionality with -l, -R, -a, -t, -r options in C"

## Clarifications

### Session 2026-03-10

- Q: When getpwuid()/getgrgid() fail to resolve UID/GID to names, what should be displayed? → A: Display UID/GID as numeric strings (e.g., "1001" "1001")
- Q: How should the "6 months" threshold be calculated for time format in -l mode? → A: Match system ls behavior exactly (implementation-defined, typically ~6 months from current time)
- Q: Which fields should have padding applied in -l mode? → A: All variable-width fields: link count, owner name, group name, and file size. Numeric fields (link count, size) are right-aligned; text fields (owner, group) are left-aligned.
- Q: What should be output when using -l mode on an empty directory? → A: Output "total 0" line (matching system ls behavior).
- Q: Should '-a' flag show the special directory entries '.' and '..'? → A: Yes, show both '.' and '..' entries (POSIX standard behavior).

## User Scenarios & Testing _(mandatory)_

### User Story 1 - Basic Directory Listing (Priority: P1)

As a user, I need to list files in a directory with their names displayed so I can see what files exist in the current or specified directory.

**Why this priority**: This is the fundamental operation of ls - listing files. Without this, no other functionality can work. This represents the absolute minimum viable product.

**Independent Test**: Can be fully tested by running `./ft_ls` or `./ft_ls [directory]` and verifying output matches system `ls` behavior for visible files (non-hidden).

**Acceptance Scenarios**:

1. **Given** current directory contains files, **When** user runs `./ft_ls`, **Then** all non-hidden files are listed
2. **Given** directory path is provided as argument, **When** user runs `./ft_ls /path/to/dir`, **Then** all non-hidden files in that directory are listed
3. **Given** multiple directory paths are provided, **When** user runs `./ft_ls dir1 dir2`, **Then** files from each directory are listed with directory headers
4. **Given** directory doesn't exist, **When** user runs `./ft_ls nonexistent`, **Then** error message is printed to stderr and program continues with remaining arguments

---

### User Story 2 - Show Hidden Files (Priority: P2)

As a user, I need to see hidden files (those starting with '.') so I can view complete directory contents including configuration files.

**Why this priority**: Hidden files are common in Unix systems (e.g., .bashrc, .gitignore). This is essential for system administration and development work.

**Independent Test**: Can be tested by running `./ft_ls -a` in directories with hidden files and comparing output to system `ls -a`.

**Acceptance Scenarios**:

1. **Given** directory contains hidden files, **When** user runs `./ft_ls -a`, **Then** all files including those starting with '.' are displayed
2. **Given** current directory, **When** user runs `./ft_ls -a`, **Then** '.' and '..' entries are shown
3. **Given** no hidden files exist, **When** user runs `./ft_ls -a`, **Then** at minimum '.' and '..' are shown

---

### User Story 3 - Detailed File Information (Priority: P2)

As a user, I need to see detailed file metadata (permissions, owner, size, modification time) so I can understand file properties and manage permissions appropriately.

**Why this priority**: The long format (-l) provides critical information for system administration, debugging permission issues, and understanding file characteristics. This is one of the most commonly used ls options.

**Independent Test**: Can be tested by running `./ft_ls -l` and verifying each field (permissions, links, owner, group, size, time, name) matches system `ls -l` output format.

**Acceptance Scenarios**:

1. **Given** files with various permissions, **When** user runs `./ft_ls -l`, **Then** permission string shows correct format (e.g., "-rw-r--r--") and files are sorted alphabetically
2. **Given** files with different owners/groups, **When** user runs `./ft_ls -l`, **Then** owner and group names are displayed correctly in sorted order with proper column alignment
3. **Given** files of various sizes, **When** user runs `./ft_ls -l`, **Then** file size in bytes is shown right-aligned and entries are sorted
4. **Given** files with different link counts, **When** user runs `./ft_ls -l`, **Then** link count numbers are right-aligned within their column
5. **Given** files with different modification times, **When** user runs `./ft_ls -l`, **Then** timestamp is formatted correctly (e.g., "Jan 15 14:23" or "Jan 15 2025") and entries are sorted by name by default
6. **Given** symbolic links, **When** user runs `./ft_ls -l`, **Then** link target is shown (e.g., "link -> target") in proper sorted position
7. **Given** special files (block/char devices), **When** user runs `./ft_ls -l`, **Then** major/minor numbers are shown instead of size in sorted output

---

### User Story 4 - Recursive Directory Traversal (Priority: P3)

As a user, I need to recursively list all files in subdirectories so I can view the entire directory tree structure.

**Why this priority**: Recursive listing is essential for exploring deep directory structures and finding files in nested folders. Common for searching project structures.

**Independent Test**: Can be tested by running `./ft_ls -R` on a directory with subdirectories and verifying all levels are traversed with proper headers.

**Acceptance Scenarios**:

1. **Given** directory with subdirectories, **When** user runs `./ft_ls -R`, **Then** files in all subdirectories are listed with directory path headers
2. **Given** nested directory structure, **When** user runs `./ft_ls -R`, **Then** traversal occurs in correct order (depth-first after sorting)
3. **Given** empty subdirectories, **When** user runs `./ft_ls -R`, **Then** directory header is shown even if empty
4. **Given** permission denied on subdirectory, **When** user runs `./ft_ls -R`, **Then** error is reported for that directory but traversal continues

---

### User Story 5 - Time-Based Sorting (Priority: P3)

As a user, I need to sort files by modification time so I can find the most recently changed files quickly.

**Why this priority**: Time-based sorting is critical for debugging, finding recent changes, and managing log files. Very commonly used in daily operations.

**Independent Test**: Can be tested by running `./ft_ls -t` on files with different modification times and verifying newest files appear first.

**Acceptance Scenarios**:

1. **Given** files with different modification times, **When** user runs `./ft_ls -t`, **Then** files are sorted with newest first
2. **Given** files modified at the same second, **When** user runs `./ft_ls -t`, **Then** secondary sort by name is applied (lexicographic)
3. **Given** `-t` combined with `-l`, **When** user runs `./ft_ls -lt`, **Then** long format is shown with time-based sorting

---

### User Story 6 - Reverse Sort Order (Priority: P3)

As a user, I need to reverse the sort order so I can see oldest files first or view results in reverse alphabetical order.

**Why this priority**: Reverse sorting is useful for finding oldest files, checking creation order, or viewing results in a different perspective.

**Independent Test**: Can be tested by running `./ft_ls -r` and verifying order is reversed compared to default. Combine with `-t` to verify it works with time sorting too.

**Acceptance Scenarios**:

1. **Given** alphabetically sorted files, **When** user runs `./ft_ls -r`, **Then** files are shown in reverse alphabetical order
2. **Given** `-r` combined with `-t`, **When** user runs `./ft_ls -tr`, **Then** files are sorted by time with oldest first
3. **Given** multiple directories, **When** user runs `./ft_ls -r dir1 dir2`, **Then** files within each directory are reverse sorted

---

### User Story 7 - Build System Integration (Priority: P1)

As a developer, I need a proper build system so I can compile the project efficiently with automatic dependency management.

**Why this priority**: Build automation is fundamental infrastructure that affects all development work. Without it, the project cannot be reliably compiled or tested.

**Independent Test**: Can be tested by running `make all`, verifying compilation succeeds, running `make` again to verify no relinking occurs, then `make fclean` and `make re` to verify full rebuild.

**Acceptance Scenarios**:

1. **Given** clean project state, **When** developer runs `make all`, **Then** both libft and ft_ls are built successfully
2. **Given** already built project, **When** developer runs `make` again, **Then** no files are recompiled or relinked
3. **Given** one source file modified, **When** developer runs `make`, **Then** only affected files are recompiled
4. **Given** built project, **When** developer runs `make clean`, **Then** all object files are removed but executables remain
5. **Given** built project, **When** developer runs `make fclean`, **Then** all object files and executables are removed
6. **Given** built project, **When** developer runs `make re`, **Then** full clean rebuild is performed

---

### Edge Cases

**Permission and Access Issues**:

- What happens when permission is denied on a directory? (Error to stderr, exit code reflects partial failure, continue processing)
- What happens when a file is deleted between readdir and stat calls? (Skip that file, continue processing)
- What happens when user doesn't have execute permission on directory? (Error message, cannot list contents)

**File System Edge Cases**:

- How are symbolic links handled? (Follow lstat behavior - show link itself, not target, except when displaying target in -l format)
- What happens with broken symbolic links? (Still shown, with appropriate indication in -l format)
- How are special files displayed? (Block/char devices show major/minor numbers in -l format, FIFOs/sockets shown with type indicator)

**Filename Handling**:

- How are filenames with spaces displayed? (Shown as-is, no escaping required for this implementation)
- How are very long filenames handled? (Displayed without truncation)
- What happens with empty directories? (No output except headers in -R mode)

**Option Combinations**:

- How do multiple options interact? (Options can be combined: -lart, -Rla, etc., each modifies behavior independently)
- What is the precedence when conflicting options are given? (Not applicable - no conflicting options in this set)

**Sorting Behavior**:

- How are '.' and '..' sorted? (Always appear first when using -a, before other entries)
- What is the collation sequence? (Standard strcmp() behavior - locale-independent byte comparison)
- How are files with identical timestamps sorted? (Secondary sort by filename, lexicographic)

**Error Handling**:

- What POSIX error handling requirements apply? (Errors must go to stderr, program continues processing remaining arguments if possible, exit code >0 if any errors occurred)
- How are memory allocation failures handled? (Print error to stderr, exit program with error code)
- How are system call failures reported? (Use perror/strerror, include context about what operation failed)

## Requirements _(mandatory)_

### Functional Requirements

#### Core Listing Requirements

- **FR-001**: Program MUST list files in the current directory when invoked with no arguments, displaying only non-hidden filenames (per POSIX ls utility behavior)

- **FR-002**: Program MUST accept one or more directory or file paths as operands and list their contents/information accordingly

- **FR-003**: Program MUST sort output alphabetically by filename using standard byte-wise comparison (strcmp behavior) when no sort-modifying options are provided

- **FR-004**: Program MUST handle multiple operands by processing each in order, displaying directory names as headers when multiple directories are listed

#### Option: -a (Show All Files)

- **FR-005**: When `-a` option is provided, program MUST display all files including hidden files (those beginning with '.')

- **FR-006**: When `-a` option is provided, program MUST include '.' and '..' entries in the output

#### Option: -l (Long Format)

- **FR-007**: When `-l` option is provided, program MUST display files in long format with the following fields in order: file type and permissions, number of hard links, owner name, group name, size in bytes, modification time, filename

- **FR-007a**: When `-l` option is provided, output MUST be sorted according to the current sort settings (default alphabetical, or by time with `-t`, reversed with `-r`)

- **FR-008**: File type and permissions field MUST be a 10-character string: first character indicates file type (- regular, d directory, l symbolic link, b block device, c character device, p FIFO, s socket), followed by 9 permission characters (rwxrwxrwx for owner, group, other)

- **FR-009**: Owner name and group name MUST be resolved from UID/GID using getpwuid() and getgrgid() respectively; if resolution fails, the numeric UID/GID MUST be displayed as a string

- **FR-010**: File size MUST be displayed in bytes (not blocks)

- **FR-011**: Modification time MUST be displayed in the format "MMM DD HH:MM" for files modified recently, or "MMM DD YYYY" for older files, matching the exact threshold calculation used by system ls (typically within approximately 6 months from current time)

- **FR-012**: For symbolic links in long format, program MUST display the link target in the format "linkname -> target" using readlink()

- **FR-013**: For block and character special files in long format, program MUST display major and minor device numbers instead of file size

- **FR-013a**: When `-l` option is provided, program MUST calculate the maximum width for link count, owner name, group name, and file size fields, then apply appropriate padding to align all columns properly, matching system ls behavior

- **FR-013b**: Numeric fields (link count, file size) MUST be right-aligned within their calculated column width; text fields (owner name, group name) MUST be left-aligned

- **FR-013c**: When `-l` option is provided, program MUST output a "total" line before file entries showing the sum of file blocks in 1024-byte units (using st_blocks from stat); for empty directories, output "total 0"

#### Option: -R (Recursive)

- **FR-014**: When `-R` option is provided, program MUST recursively list contents of all subdirectories

- **FR-015**: Recursive traversal MUST display a blank line before each subdirectory's contents (except the first) and print the directory path followed by colon as a header

- **FR-016**: Recursive traversal MUST process directories in sorted order as they appear in the parent directory listing

- **FR-017**: When permission denied on a subdirectory during recursive traversal, program MUST print an error to stderr but continue processing other directories

#### Option: -t (Sort by Time)

- **FR-018**: When `-t` option is provided, program MUST sort files by modification time (st_mtime) instead of filename, with newest files first

- **FR-019**: When files have identical modification times, program MUST use filename as secondary sort (lexicographic)

#### Option: -r (Reverse Sort)

- **FR-020**: When `-r` option is provided, program MUST reverse the sort order (whether sorting by name or time)

- **FR-021**: Option `-r` MUST work in combination with other sort options (e.g., `-tr` sorts by time oldest-first)

#### Option Parsing Requirements

- **FR-022**: Program MUST support options in separate format (e.g., `-l -a -t`) and combined format (e.g., `-lat`)

- **FR-023**: Program MUST accept options in any order with consistent behavior

- **FR-024**: Program MUST treat any argument not starting with '-' (or after '--') as an operand (file/directory path)

#### Error Handling Requirements

- **FR-025**: All error messages MUST be written to stderr (file descriptor 2)

- **FR-026**: When a specified file or directory does not exist, program MUST print error message including the path that failed and continue processing remaining operands

- **FR-027**: When permission is denied to read a directory, program MUST print error message to stderr and skip that directory

- **FR-028**: Program MUST exit with status 0 if all operations succeeded, and >0 if any errors occurred

- **FR-029**: Memory allocation failures MUST result in error message to stderr and program exit

- **FR-030**: System call failures (opendir, stat, lstat, etc.) MUST be reported using perror() or strerror() with appropriate context

#### Implementation Constraints

- **FR-031**: Program MUST be implemented in C language only

- **FR-032**: Program MAY use functions from a custom `libft` library in addition to the following system functions: write, opendir, readdir, closedir, stat, lstat, getpwuid, getgrgid, listxattr, getxattr, time, ctime, readlink, malloc, free, perror, strerror, exit

- **FR-032a**: Program MUST use `ft_printf` (from libft) for formatted output instead of standard printf family functions

- **FR-033**: Program MUST NOT implement multi-column format for output when `-l` is not used (single-column format is acceptable)

- **FR-034**: Program is NOT required to handle ACLs (Access Control Lists) or extended attributes beyond basic file information

- **FR-035**: Display format (padding, spacing) SHOULD match system ls command as closely as possible, with all required information present

#### Build System Requirements

- **FR-036**: Project MUST include a Makefile with the following targets: `all`, `clean`, `fclean`, `re`

- **FR-037**: Makefile MUST build both the main ft_ls executable and the libft library

- **FR-038**: Makefile MUST NOT relink if source files have not changed (proper dependency tracking required)

- **FR-039**: `clean` target MUST remove object files, `fclean` MUST remove object files and executables, `re` MUST perform fclean followed by all

- **FR-040**: libft MUST be built in its own directory (e.g., `libft/`) and linked into the final ft_ls executable

### Key Entities

- **File Entry**: Represents a file system entry with attributes: name, type (regular/directory/link/special), permissions (owner/group/other read/write/execute), owner UID/name, group GID/name, size in bytes, modification timestamp, link target (for symlinks), device numbers (for special files)

- **Directory Context**: Represents a directory being processed with attributes: path, file descriptor from opendir, list of contained file entries, sort order (name/time, normal/reverse), recursion depth

- **Program Options**: Represents command-line options with boolean flags: show_all (-a), long_format (-l), recursive (-R), sort_by_time (-t), reverse_sort (-r)

## Success Criteria _(mandatory)_

The feature will be considered successful when:

1. **Behavioral Compatibility**: Output matches system `ls` command for all 5 supported options and their combinations in common scenarios (verified by side-by-side comparison tests)

2. **Correctness**: All edge cases (permissions errors, symbolic links, special files, empty directories) are handled identically to system `ls` behavior

3. **POSIX Compliance**: Implementation adheres to POSIX specification for the supported subset of ls functionality

4. **Error Handling**: All error conditions result in appropriate messages to stderr with correct exit codes, allowing graceful continuation when possible

5. **Performance**: Program can list directories with 1000+ files without noticeable delay (<1 second on standard hardware)

6. **Memory Safety**: No memory leaks detected when processing typical directory structures (verified with valgrind or similar tools)

7. **Code Quality**: Implementation follows modular architecture per constitution (separate modules for parsing, filesystem ops, sorting, formatting, error handling)

## Assumptions

1. Target platform is POSIX-compliant Unix-like system (Linux, BSD, macOS)

2. Standard C library and POSIX functions are available and behave according to specification

3. File system follows standard Unix semantics (inodes, hard links, symbolic links, permissions)

4. Character encoding is ASCII or UTF-8 compatible (no special multibyte character handling required beyond what the system provides)

5. Terminal width is not a constraint (no intelligent column wrapping needed - single column output is acceptable for non-long format)

6. Timestamps will be formatted using system locale settings via ctime/strftime behavior

7. libft library provides ft_printf and other utility functions compatible with standard C library behavior

8. No special handling needed for extremely large files (beyond 2GB) - standard stat structure suffices

9. Testing will be performed against GNU ls or BSD ls as reference implementations

10. "Identical display" allows for minor formatting differences in padding/alignment as long as all information is present and readable

11. Extended attributes (listxattr/getxattr) are provided as allowed functions but not required to be displayed, consistent with FR-034

## Out of Scope

- Options not specified (-1, -C, -x, -m, -i, -s, -h, -g, -o, -n, -L, -H, -F, etc.)
- Multi-column output formatting for non-long format
- Color output or terminal formatting codes
- Intelligent terminal width detection and column layout
- ACL (Access Control Lists) display
- Extended attributes display (beyond basic file info)
- SELinux context display
- Inode number display
- Block size display
- Human-readable file sizes (KB, MB, GB)
- Follow symlinks behavior (-L option)
- Special sorting orders (size, extension, version)
- Time fields other than modification time (access, change times)
- Recursive follow of symlinks during -R traversal
- Internationalization (i18n) and localization (l10n) beyond basic locale-aware time formatting

## Dependencies

- POSIX-compliant C compiler (gcc, clang)
- POSIX system headers: dirent.h, sys/stat.h, sys/types.h, pwd.h, grp.h, time.h, sys/xattr.h (if available)
- Standard C library with POSIX extensions
- Unix-like operating system with POSIX file system semantics
- System ls command available for reference testing and behavioral comparison
- libft library (custom C utility library providing ft_printf and other utility functions)
- make utility for build automation

## References

- IEEE Std 1003.1-2024 (POSIX.1-2024) - ls utility specification
- Open Group Base Specifications Issue 8 - ls command
- GNU coreutils ls implementation (for behavioral reference)
- BSD ls implementation (for behavioral reference)
- Project Constitution: `/root/Projects/ai/ft_ls/.specify/memory/constitution.md`

  These must be technology-agnostic and measurable.
  -->

### Measurable Outcomes

- **SC-001**: [Measurable metric, e.g., "Users can complete account creation in under 2 minutes"]
- **SC-002**: [Measurable metric, e.g., "System handles 1000 concurrent users without degradation"]
- **SC-003**: [User satisfaction metric, e.g., "90% of users successfully complete primary task on first attempt"]
- **SC-004**: [Business metric, e.g., "Reduce support tickets related to [X] by 50%"]
