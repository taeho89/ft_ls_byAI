#!/bin/bash
# tests/integration/test_long_format.sh
# Tests -l flag (User Story 3 — long format).
# Run from the repository root.

PASS=0
FAIL=0

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_long_format.sh ==="

if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# T1: -l matches ls -l on mixed_types
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -l tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -l tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-l output matches ls -l"
else
    fail "-l output differs from ls -l:"
    echo "$diff_out"
fi

# T2: -l on empty directory shows "total 0" only
out=$(LC_ALL=C TZ=UTC0 ./ft_ls -l tests/fixtures/empty_dir 2>/dev/null)
if [ "$out" = "total 0" ]; then
    ok "-l empty directory shows 'total 0'"
else
    fail "-l empty directory should show 'total 0', got: '$out'"
fi

# T3: Symlink shown with arrow
out=$(LC_ALL=C TZ=UTC0 ./ft_ls -l tests/fixtures/mixed_types 2>/dev/null)
if echo "$out" | grep -q "link_to_apple -> apple"; then
    ok "-l shows symlink arrow format"
else
    fail "-l should show 'link_to_apple -> apple'"
fi

# T4: -la matches ls -la
diff_out=$(diff \
    <(LC_ALL=C TZ=UTC0 ./ft_ls -la tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C TZ=UTC0 ls    -la tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-la output matches ls -la"
else
    fail "-la output differs from ls -la:"
    echo "$diff_out"
fi

# T5: FIFO shown with 'p' type
if echo "$out" | grep -q "^p"; then
    ok "-l shows FIFO with 'p' type character"
else
    fail "-l should show FIFO with 'p' type character"
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
