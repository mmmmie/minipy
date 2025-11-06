#!/bin/bash

make clean
cmake .
make

if [ $? -ne 0 ]; then
    echo "Compilation failed. Aborting tests."
    exit 1
fi

echo "Running Tests..."

TEST_DIR="tests"
PASS_COUNT=0
FAIL_COUNT=0

for test_input in $TEST_DIR/inputs/*.py; do
    test_name=$(basename "$test_input" .py)
    expected_output="$TEST_DIR/outputs/${test_name}_expected.txt"
    actual_output="$TEST_DIR/outputs/${test_name}_actual.txt"

    mkdir -p "$TEST_DIR/outputs/"

    python3 "$test_input" 2>/dev/null > "$expected_output"
    ./minipy "$test_input" 2>/dev/null > "$actual_output"

    if diff "$expected_output" "$actual_output" > /dev/null; then
        echo "Test $test_name: PASSED"
        ((PASS_COUNT++))
    else
        echo "Test $test_name: FAILED"
        echo "Diff:"
        diff "$expected_output" "$actual_output"
        ((FAIL_COUNT++))
    fi
done

echo "Tests Complete. Passed: $PASS_COUNT, Failed: $FAIL_COUNT"

if [ $FAIL_COUNT -eq 0 ]; then
    echo "All tests passed!"
else
    echo "Some tests failed. Check the diffs above."
fi
