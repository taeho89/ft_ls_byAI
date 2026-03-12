#!/bin/bash
# tests/integration/test_sort_time.sh
# Tests -t flag (User Story 5 — time-based sort).
# Run from the repository root.

PASS=0
FAIL=0

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_sort_time.sh ==="

if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# T1: -t matches ls -t
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -t tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -t tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-t output matches ls -t"
else
    fail "-t output differs from ls -t:"
    echo "$diff_out"
fi

# T2: -lt matches ls -lt
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -lt tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -lt tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-lt output matches ls -lt"
else
    fail "-lt output differs from ls -lt:"
    echo "$diff_out"
fi

# T3: Tie-breaking by name — create two files with identical mtime
TMPDIR=$(mktemp -d)
touch -d "2025-06-01 12:00:00" "$TMPDIR/zzz"
touch -d "2025-06-01 12:00:00" "$TMPDIR/aaa"
touch -d "2025-06-01 12:00:00" "$TMPDIR/mmm"

diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -t "$TMPDIR" 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -t "$TMPDIR" 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-t tie-breaking by name matches ls -t"
else
    fail "-t tie-breaking by name differs from ls -t:"
    echo "$diff_out"
fi
rm -rf "$TMPDIR"

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
