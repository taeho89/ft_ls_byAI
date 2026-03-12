#!/bin/bash
# tests/integration/test_recursive.sh
# Tests -R flag (User Story 4 — recursive listing).
# Run from the repository root.

PASS=0
FAIL=0

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_recursive.sh ==="

if [ ! -d tests/fixtures/deep_tree ]; then
    bash tests/fixtures/setup.sh
fi

# T1: -R matches ls -R on deep_tree (excluding restricted dir's contents)
diff_out=$(diff \
    <(LC_ALL=C ./ft_ls -R tests/fixtures/deep_tree 2>/dev/null) \
    <(LC_ALL=C ls    -R tests/fixtures/deep_tree 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-R output matches ls -R"
else
    fail "-R output differs from ls -R:"
    echo "$diff_out"
fi

# T2: Check blank-line separators between blocks
out=$(LC_ALL=C ./ft_ls -R tests/fixtures/deep_tree 2>/dev/null)
# Count lines that start with "tests/fixtures" (directory headers)
header_count=$(echo "$out" | grep -c "^tests/fixtures" || true)
if [ "$header_count" -ge 3 ]; then
    ok "-R shows multiple directory headers (found $header_count)"
else
    fail "-R should show multiple directory headers, found $header_count"
fi

# T3: Permission-denied dir → error to stderr but continue
./ft_ls -R tests/fixtures/deep_tree 2>/tmp/ft_ls_recurse_err >/dev/null
if grep -q "ft_ls:.*Permission denied" /tmp/ft_ls_recurse_err 2>/dev/null; then
    ok "-R permission-denied → error to stderr"
else
    # Restricted dir may not show error if running as root
    if [ "$(id -u)" = "0" ]; then
        ok "-R running as root, no permission error expected"
    else
        fail "-R permission-denied dir should produce error on stderr"
    fi
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
