#!/usr/bin/env bash
set -u

BIN="${1:?usage: smoke_test.sh <path-to-binary>}"
FAILED=0
OUTPUT=""

all_coordinates() {
    for row in A B C D E F G H I; do
        for col in 1 2 3 4 5 6 7 8 9; do
            echo "$row$col"
        done
    done
}

run_game() {
    local seed="$1"
    OUTPUT="$(timeout 20 "$BIN" --seed "$seed" 2>&1)"
    local status=$?
    if [ "$status" -ne 0 ]; then
        echo "  program exited with status $status"
        return 1
    fi
}

expect() {
    if ! grep -qF -- "$1" <<< "$OUTPUT"; then
        echo "  expected output to contain: $1"
        return 1
    fi
}

expect_not() {
    if grep -qF -- "$1" <<< "$OUTPUT"; then
        echo "  expected output NOT to contain: $1"
        return 1
    fi
}

check() {
    local name="$1"
    shift
    if "$@"; then
        echo "PASS $name"
    else
        echo "FAIL $name"
        FAILED=1
    fi
}

test_full_game_vs_ai() {
    run_game 1 < <(all_coordinates) &&
    expect "koniec gry! wygrywa:"
}

test_invalid_coordinates_rejected() {
    run_game 2 < <(printf 'Z1\nA0\nA10\nhello\n') &&
    [ "$(grep -c "bledna wspolrzedna" <<< "$OUTPUT")" -eq 4 ] &&
    expect "koniec danych wejsciowych"
}

test_repeated_attack_rejected() {
    run_game 3 < <(printf 'a1\nA1\n') &&
    expect "Pozycja juz byla podana!"
}

test_lowercase_coordinates_accepted() {
    run_game 4 < <(all_coordinates | tr 'A-I' 'a-i') &&
    expect "koniec gry! wygrywa:" &&
    expect_not "bledna wspolrzedna"
}

test_eof_exits_cleanly() {
    run_game 5 < /dev/null &&
    expect "koniec danych wejsciowych"
}

check "full game vs AI finishes"          test_full_game_vs_ai
check "invalid coordinates are rejected"  test_invalid_coordinates_rejected
check "repeated attack is rejected"       test_repeated_attack_rejected
check "lowercase coordinates accepted"    test_lowercase_coordinates_accepted
check "EOF exits cleanly"                 test_eof_exits_cleanly

exit $FAILED
