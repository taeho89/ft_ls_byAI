#!/bin/bash
# tests/integration/test_hidden.sh
# Tests -a flag (User Story 2 — show hidden files).
# Run from the repository root.

PASS=0
FAIL=0

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_hidden.sh ==="

if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# T1: -a matches ls -a (includes . and ..)
diff_out=$(diff \
    <(LC_ALL=C ./ft_ls -a tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C ls    -a tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "-a listing matches ls -a"
else
    fail "-a listing differs from ls -a:"
    echo "$diff_out"
fi

# T2: Without -a, hidden files are absent
out=$(LC_ALL=C ./ft_ls tests/fixtures/mixed_types 2>/dev/null)
if echo "$out" | grep -q "^\.hidden$"; then
    fail "without -a, .hidden should not appear"
else
    ok "without -a, .hidden absent"
fi

# T3: With -a, . appears
out=$(LC_ALL=C ./ft_ls -a tests/fixtures/mixed_types 2>/dev/null)
if echo "$out" | grep -q "^\.$"; then
    ok "-a shows . entry"
else
    fail "-a should show . entry"
fi

# T4: With -a, .. appears
if echo "$out" | grep -q "^\.\.$"; then
    ok "-a shows .. entry"
else
    fail "-a should show .. entry"
fi

# T5: -a on empty dir shows only . and ..
out=$(LC_ALL=C ./ft_ls -a tests/fixtures/empty_dir 2>/dev/null)
ls_out=$(LC_ALL=C ls -a tests/fixtures/empty_dir 2>/dev/null)
if [ "$out" = "$ls_out" ]; then
    ok "-a on empty directory matches ls -a"
else
    fail "-a on empty directory differs from ls -a"
    diff <(echo "$out") <(echo "$ls_out")
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
