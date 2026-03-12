#!/bin/bash
# tests/fixtures/setup.sh
# Creates deterministic test fixture directory trees.
# Run from the repository root: bash tests/fixtures/setup.sh

set -e

FIXTURES="$(cd "$(dirname "$0")" && pwd)"

echo "Setting up test fixtures in $FIXTURES ..."

# ── empty_dir ────────────────────────────────────────────────────────────────
rm -rf "$FIXTURES/empty_dir"
mkdir -p "$FIXTURES/empty_dir"

# ── mixed_types ──────────────────────────────────────────────────────────────
rm -rf "$FIXTURES/mixed_types"
mkdir -p "$FIXTURES/mixed_types"

# Regular files (varied names including uppercase, leading letters)
touch "$FIXTURES/mixed_types/apple"
touch "$FIXTURES/mixed_types/Banana"
touch "$FIXTURES/mixed_types/cherry"
touch "$FIXTURES/mixed_types/Date"
touch "$FIXTURES/mixed_types/elderberry"
touch "$FIXTURES/mixed_types/fig"
touch "$FIXTURES/mixed_types/Grape"
touch "$FIXTURES/mixed_types/hello.txt"
touch "$FIXTURES/mixed_types/world.c"

# Hidden file (for -a tests)
touch "$FIXTURES/mixed_types/.hidden"
touch "$FIXTURES/mixed_types/.secret"

# Subdirectory
mkdir -p "$FIXTURES/mixed_types/subdir"
touch "$FIXTURES/mixed_types/subdir/nested_file"

# Symlink
ln -sf apple "$FIXTURES/mixed_types/link_to_apple"

# FIFO (named pipe)
mkfifo "$FIXTURES/mixed_types/myfifo" 2>/dev/null || true

# Socket (best-effort; skip if nc unavailable)
# python3 -c "import socket,os;s=socket.socket(socket.AF_UNIX);s.bind('$FIXTURES/mixed_types/mysocket')" 2>/dev/null || true

# Set known timestamps for sort tests (staggered with 2s gaps)
touch -d "2025-01-01 10:00:00" "$FIXTURES/mixed_types/apple"
touch -d "2025-01-01 10:00:02" "$FIXTURES/mixed_types/Banana"
touch -d "2025-01-01 10:00:04" "$FIXTURES/mixed_types/cherry"
touch -d "2025-01-01 10:00:06" "$FIXTURES/mixed_types/Date"
touch -d "2025-01-01 10:00:08" "$FIXTURES/mixed_types/elderberry"
touch -d "2025-01-01 10:00:10" "$FIXTURES/mixed_types/fig"
touch -d "2025-01-01 10:00:12" "$FIXTURES/mixed_types/Grape"
touch -d "2025-01-01 10:00:14" "$FIXTURES/mixed_types/hello.txt"
touch -d "2025-01-01 10:00:16" "$FIXTURES/mixed_types/world.c"

# ── deep_tree ─────────────────────────────────────────────────────────────────
rm -rf "$FIXTURES/deep_tree"
mkdir -p "$FIXTURES/deep_tree/level1a/level2"
mkdir -p "$FIXTURES/deep_tree/level1b"

touch "$FIXTURES/deep_tree/root_file"
touch "$FIXTURES/deep_tree/level1a/file_a1"
touch "$FIXTURES/deep_tree/level1a/file_a2"
touch "$FIXTURES/deep_tree/level1a/level2/deep_file"
touch "$FIXTURES/deep_tree/level1b/file_b1"

# Directory with restricted permissions for error handling test
mkdir -p "$FIXTURES/deep_tree/restricted"
touch "$FIXTURES/deep_tree/restricted/secret"
chmod 000 "$FIXTURES/deep_tree/restricted" 2>/dev/null || true

echo "Done."
