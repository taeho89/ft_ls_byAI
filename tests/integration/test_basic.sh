#!/bin/bash
# tests/integration/test_basic.sh
# Tests basic directory listing (User Story 1 — no flags).
# Run from the repository root.

PASS=0
FAIL=0
FT_LS="./ft_ls"

ok()  { echo "  PASS: $1"; PASS=$((PASS+1)); }
fail(){ echo "  FAIL: $1"; FAIL=$((FAIL+1)); }

echo "=== test_basic.sh ==="

# Ensure fixtures exist
if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# T1: Basic listing matches system ls (visible files only)
diff_out=$(diff \
    <(LC_ALL=C ./ft_ls tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C ls    tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "basic listing matches ls"
else
    fail "basic listing differs from ls:"
    echo "$diff_out"
fi

# T2: Empty directory produces no output (just a blank)
out=$(LC_ALL=C ./ft_ls tests/fixtures/empty_dir 2>/dev/null)
if [ -z "$out" ]; then
    ok "empty directory produces no output"
else
    fail "empty directory should produce no output, got: $out"
fi

# T3: Multi-directory operands — each gets a header
diff_out=$(diff \
    <(LC_ALL=C ./ft_ls tests/fixtures/empty_dir tests/fixtures/mixed_types 2>/dev/null) \
    <(LC_ALL=C ls    tests/fixtures/empty_dir tests/fixtures/mixed_types 2>/dev/null))
if [ -z "$diff_out" ]; then
    ok "multi-directory operands match ls"
else
    fail "multi-directory operands differ from ls:"
    echo "$diff_out"
fi

# T4: Non-existent path → stderr error, exit code > 0
./ft_ls /nonexistent_42ft_ls_path 2>/tmp/ft_ls_err >/dev/null
exit_code=$?
if [ $exit_code -gt 0 ]; then
    ok "non-existent path → exit code > 0 ($exit_code)"
else
    fail "non-existent path should exit > 0, got $exit_code"
fi
if grep -q "ft_ls:" /tmp/ft_ls_err; then
    ok "non-existent path → stderr message contains 'ft_ls:'"
else
    fail "non-existent path → stderr should contain 'ft_ls:', got: $(cat /tmp/ft_ls_err)"
fi

# T5: Permission-denied directory → stderr error, continue
if [ "$(id -u)" -eq 0 ]; then
    ok "permission-denied dir skipped (running as root)"
else
    out=$(LC_ALL=C ./ft_ls tests/fixtures/deep_tree/restricted tests/fixtures/empty_dir 2>/tmp/ft_ls_err2)
    exit_code=$?
    if [ $exit_code -gt 0 ]; then
        ok "permission-denied dir → exit code > 0"
    else
        fail "permission-denied dir should have exit code > 0, got $exit_code"
    fi
fi

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ]
