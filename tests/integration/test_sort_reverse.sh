#!/bin/bash
# tests/integration/test_sort_reverse.sh
# Tests -r flag (User Story 6 — reverse sort).
# Run from the repository root.

PASS=0
FAIL=0

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_sort_reverse.sh ==="

if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# T1: -r matches ls -r
diff_out=$(diff \
    <(LC_ALL=C ./ft_ls -r tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C ls    -r tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-r output matches ls -r"
else
    fail "-r output differs from ls -r:"
    echo "$diff_out"
fi

# T2: -tr matches ls -tr
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -tr tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -tr tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-tr output matches ls -tr"
else
    fail "-tr output differs from ls -tr:"
    echo "$diff_out"
fi

# T3: -lr matches ls -lr
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -lr tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -lr tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-lr output matches ls -lr"
else
    fail "-lr output differs from ls -lr:"
    echo "$diff_out"
fi

# T4: -ltr matches ls -ltr
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -ltr tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -ltr tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-ltr output matches ls -ltr"
else
    fail "-ltr output differs from ls -ltr:"
    echo "$diff_out"
fi

# T5: Identical-mtime reverse tie-breaking
TMPDIR=$(mktemp -d)
touch -d "2025-06-01 12:00:00" "$TMPDIR/zzz"
touch -d "2025-06-01 12:00:00" "$TMPDIR/aaa"
touch -d "2025-06-01 12:00:00" "$TMPDIR/mmm"

diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -tr "$TMPDIR" 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -tr "$TMPDIR" 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-tr identical-mtime tie-breaking matches ls -tr"
else
    fail "-tr identical-mtime tie-breaking differs from ls -tr:"
    echo "$diff_out"
fi
rm -rf "$TMPDIR"

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
