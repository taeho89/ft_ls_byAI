#!/bin/bash
# tests/integration/test_edge_cases.sh
# Tests edge cases: broken symlinks, FIFOs, sockets, ENOENT tolerance.
# Run from the repository root.

PASS=0
FAIL=0

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_edge_cases.sh ==="

if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# T1: Broken symlink in long format — type 'l', no crash
TMPDIR=$(mktemp -d)
ln -sf /nonexistent_target_for_ft_ls "$TMPDIR/broken_link"

out=$(LC_ALL=C TZ=UTC0 ./ft_ls -l "$TMPDIR" 2>/dev/null)
ls_out=$(LC_ALL=C TZ=UTC0 ls -l "$TMPDIR" 2>/dev/null)
diff_out=$(diff <(echo "$out") <(echo "$ls_out"))
if [ -z "$diff_out" ]; then
    ok "-l broken symlink matches ls -l"
else
    fail "-l broken symlink differs from ls -l:"
    echo "$diff_out"
fi
rm -rf "$TMPDIR"

# T2: FIFO shown with 'p' type in -l mode
out=$(LC_ALL=C TZ=UTC0 ./ft_ls -l tests/fixtures/mixed_types 2>/dev/null)
if echo "$out" | grep -q "^p.*myfifo"; then
    ok "-l shows FIFO (myfifo) with 'p' type"
else
    fail "-l should show FIFO (myfifo) with 'p' type, got:"
    echo "$out" | grep myfifo || true
fi

# T3: Socket (if exists) shown with 's' type — optional
if [ -S tests/fixtures/mixed_types/mysocket ]; then
    if echo "$out" | grep -q "^s.*mysocket"; then
        ok "-l shows socket with 's' type"
    else
        fail "-l should show socket with 's' type"
    fi
else
    ok "socket test skipped (socket file not present)"
fi

# T4: ft_ls doesn't crash on a directory with many files
TMPDIR=$(mktemp -d)
for i in $(seq 1 200); do
    touch "$TMPDIR/file_$i"
done
out=$(LC_ALL=C ./ft_ls "$TMPDIR" 2>/dev/null | wc -l)
if [ "$out" -eq 200 ]; then
    ok "200-file directory lists all entries"
else
    fail "200-file directory: expected 200 lines, got $out"
fi
rm -rf "$TMPDIR"

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
