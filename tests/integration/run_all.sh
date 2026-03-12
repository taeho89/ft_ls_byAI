#!/bin/bash
# tests/integration/run_all.sh
# Master test runner — runs all test_*.sh scripts.
# Run from the repository root: bash tests/integration/run_all.sh

echo "=============================="
echo " ft_ls Integration Test Suite"
echo " LC_ALL=C  TZ=UTC0"
echo "=============================="
echo ""

export LC_ALL=C
export TZ=UTC0

TOTAL_PASS=0
TOTAL_FAIL=0
SCRIPTS_DIR="$(cd "$(dirname "$0")" && pwd)"

# Ensure fixtures are set up
if [ ! -d tests/fixtures/mixed_types ]; then
    bash tests/fixtures/setup.sh
fi

# Ensure ft_ls is built
if [ ! -x ./ft_ls ]; then
    echo "ERROR: ./ft_ls not found. Run 'make' first."
    exit 1
fi

run_script() {
    local script="$1"
    if [ -x "$script" ] || [ -f "$script" ]; then
        output=$(bash "$script" 2>&1)
        pass=$(echo "$output" | grep -c "  PASS:" || true)
        fail=$(echo "$output" | grep -c "  FAIL:" || true)
        echo "$output"
        TOTAL_PASS=$((TOTAL_PASS + pass))
        TOTAL_FAIL=$((TOTAL_FAIL + fail))
    else
        echo "WARNING: $script not found or not executable"
    fi
    echo ""
}

run_script "$SCRIPTS_DIR/test_basic.sh"
run_script "$SCRIPTS_DIR/test_hidden.sh"
run_script "$SCRIPTS_DIR/test_long_format.sh"
run_script "$SCRIPTS_DIR/test_recursive.sh"
run_script "$SCRIPTS_DIR/test_sort_time.sh"
run_script "$SCRIPTS_DIR/test_sort_reverse.sh"
run_script "$SCRIPTS_DIR/test_edge_cases.sh"

echo "=============================="
echo " TOTAL: $TOTAL_PASS passed, $TOTAL_FAIL failed"
echo "=============================="

[ $TOTAL_FAIL -eq 0 ]
