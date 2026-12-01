#!/usr/bin/env bash
set -u

BIN="${1:?usage: smoke_test.sh <path-to-binary>}"
FAILED=0
OUTPUT=""

lines() {
    printf '%s\n' "$@"
}

count() {
    grep -oF -- "$1" <<< "$OUTPUT" | wc -l
}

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
    run_game 1 < <(lines 1 n; all_coordinates; lines 0) &&
    expect "koniec gry! wygrywa:" &&
    expect "do zobaczenia!"
}

test_invalid_coordinates_rejected() {
    run_game 2 < <(lines 1 n Z1 A0 A10 hello) &&
    [ "$(count "bledna wspolrzedna")" -eq 4 ] &&
    expect "koniec danych wejsciowych"
}

test_repeated_attack_rejected() {
    run_game 3 < <(lines 1 n a1 A1) &&
    expect "Pozycja juz byla podana!"
}

test_lowercase_coordinates_accepted() {
    run_game 4 < <(lines 1 n; all_coordinates | tr 'A-I' 'a-i') &&
    expect "koniec gry! wygrywa:" &&
    expect_not "bledna wspolrzedna"
}

test_eof_exits_cleanly() {
    run_game 5 < /dev/null &&
    expect "koniec danych wejsciowych"
}

test_menu_exit() {
    run_game 6 < <(lines 0) &&
    expect "do zobaczenia!" &&
    expect_not "grasz z SI"
}

test_menu_rejects_invalid_choice() {
    run_game 7 < <(lines 5 abc -1 "" 0) &&
    [ "$(count "podaj liczbe od 0 do 2")" -eq 4 ] &&
    expect "do zobaczenia!"
}

test_menu_returns_after_game() {
    run_game 8 < <(lines 1 n; all_coordinates; lines 1 n; all_coordinates; lines 0) &&
    [ "$(count "koniec gry! wygrywa:")" -eq 2 ] &&
    expect "do zobaczenia!"
}

test_manual_ship_placement() {
    run_game 9 < <(lines 1 t A1 1 C1 2 C5 1 I9; all_coordinates) &&
    expect "wszystkie statki ustawione!" &&
    expect "koniec gry! wygrywa:" &&
    expect "A o o o o . . . . ." &&
    expect "C o . . . o o . . ." &&
    expect "E o . . . . . . . ." &&
    expect "I . . . . . . . . o"
}

test_manual_placement_rejects_invalid() {
    run_game 10 < <(lines 1 t A7 1 X1 A1 1 B1 1 A5 1 I8 1 C1 2) &&
    [ "$(count "statek wychodzi poza plansze lub styka sie z innym statkiem")" -eq 4 ] &&
    [ "$(count "bledna wspolrzedna")" -eq 1 ] &&
    expect "statek 2-polowy"
}

hot_seat_turns() {
    all_coordinates | while read -r cell; do
        lines "" "$cell" "" "" "$cell" ""
    done
}

test_hot_seat_full_game() {
    run_game 11 < <(lines 2 Ala Ola n "" n ""; hot_seat_turns) &&
    expect "Ala ustawia statki" &&
    expect "Ola ustawia statki" &&
    expect "tura gracza Ala" &&
    expect "tura gracza Ola" &&
    grep -qE "koniec gry! wygrywa: (Ala|Ola)" <<< "$OUTPUT"
}

test_hot_seat_default_names() {
    run_game 12 < <(lines 2 "" "" n "" n "") &&
    expect "Gracz 1 ustawia statki" &&
    expect "tura gracza Gracz 1"
}

test_hot_seat_hides_enemy_ships() {
    run_game 13 < <(lines 2 Ala Ola n "" n "" "") &&
    local enemy_board
    enemy_board="$(sed -n '/plansza przeciwnika (Ola)/,/^I /p' <<< "$OUTPUT")" &&
    [ -n "$enemy_board" ] &&
    ! grep -q "o" <<< "$(tail -n +2 <<< "$enemy_board")"
}

check "full game vs AI finishes"       test_full_game_vs_ai
check "invalid coordinates are rejected"  test_invalid_coordinates_rejected
check "repeated attack is rejected"       test_repeated_attack_rejected
check "lowercase coordinates accepted"    test_lowercase_coordinates_accepted
check "EOF exits cleanly"                 test_eof_exits_cleanly
check "menu exit option"                  test_menu_exit
check "menu rejects invalid choice"       test_menu_rejects_invalid_choice
check "menu returns after a game"         test_menu_returns_after_game
check "manual ship placement"             test_manual_ship_placement
check "manual placement rejects invalid"  test_manual_placement_rejects_invalid
check "hot-seat full game"                test_hot_seat_full_game
check "hot-seat default player names"     test_hot_seat_default_names
check "hot-seat hides enemy ships"        test_hot_seat_hides_enemy_ships

exit $FAILED
