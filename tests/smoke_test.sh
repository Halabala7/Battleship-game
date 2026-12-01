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
    shift
    OUTPUT="$(timeout 20 "$BIN" --seed "$seed" "$@" 2>&1)"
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
    run_game 1 < <(lines 1 1 n; all_coordinates; lines 0) &&
    expect "koniec gry! wygrywa:" &&
    expect "do zobaczenia!"
}

test_invalid_coordinates_rejected() {
    run_game 2 < <(lines 1 1 n Z1 A0 A10 hello) &&
    [ "$(count "bledna wspolrzedna")" -eq 4 ] &&
    expect "koniec danych wejsciowych"
}

test_repeated_attack_rejected() {
    run_game 3 < <(lines 1 1 n a1 A1) &&
    expect "Pozycja juz byla podana!"
}

test_lowercase_coordinates_accepted() {
    run_game 4 < <(lines 1 1 n; all_coordinates | tr 'A-I' 'a-i') &&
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
    [ "$(count "podaj liczbe od 0 do 3")" -eq 4 ] &&
    expect "do zobaczenia!"
}

test_menu_returns_after_game() {
    run_game 8 < <(lines 1 1 n; all_coordinates; lines 1 1 n; all_coordinates; lines 0) &&
    [ "$(count "koniec gry! wygrywa:")" -eq 2 ] &&
    expect "do zobaczenia!"
}

test_manual_ship_placement() {
    run_game 9 < <(lines 1 1 t A1 1 C1 2 C5 1 I9; all_coordinates) &&
    expect "wszystkie statki ustawione!" &&
    expect "koniec gry! wygrywa:" &&
    expect "A o o o o . . . . ." &&
    expect "C o . . . o o . . ." &&
    expect "E o . . . . . . . ." &&
    expect "I . . . . . . . . o"
}

test_manual_placement_rejects_invalid() {
    run_game 10 < <(lines 1 1 t A7 1 X1 A1 1 B1 1 A5 1 I8 1 C1 2) &&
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

ai_wins() {
    local level="$1" wins=0
    for seed in 21 22 23 24 25 26 27 28 29 30; do
        run_game "$seed" < <(lines 1 "$level" n; all_coordinates) || return 1
        grep -q "wygrywa: SI" <<< "$OUTPUT" && wins=$((wins + 1))
    done
    echo "$wins"
}

test_smart_ai_beats_random_ai() {
    local easy hard
    easy="$(ai_wins 1)" && hard="$(ai_wins 2)" || return 1
    echo "  AI wins out of 10: easy=$easy hard=$hard"
    [ "$hard" -gt "$easy" ]
}

test_smart_ai_follows_up_hits() {
    run_game 31 < <(lines 1 2 n; all_coordinates) &&
    awk '
        /^SI strzela w / { shot = $4; getline result
            if (last_hit != "") {
                same_row = substr(shot, 1, 1) == substr(last_hit, 1, 1)
                same_col = substr(shot, 2, 1) == substr(last_hit, 2, 1)
                if (!same_row && !same_col) { print "  shot " shot " ignores hit at " last_hit; bad = 1 }
            }
            last_hit = (result == "Trafiony!") ? shot : ""
        }
        END { exit bad }' <<< "$OUTPUT"
}

test_sunk_ship_is_marked() {
    run_game 32 < <(lines 1 1 n; all_coordinates) &&
    expect "Trafiony, zatopiony!" &&
    grep -qE "^[A-I] .*#" <<< "$OUTPUT"
}

ESC=$'\033'

test_no_colors_when_piped() {
    run_game 33 < <(lines 1 1 n; all_coordinates) &&
    expect_not "$ESC["
}

test_colors_can_be_forced() {
    run_game 34 --color < <(lines 1 1 n A1 B2 C3) &&
    expect "$ESC[32mo$ESC[0m" &&
    expect "$ESC[2m.$ESC[0m"
}

test_no_color_flag_wins() {
    run_game 35 --color --no-color < <(lines 1 1 n A1) &&
    expect_not "$ESC["
}

test_no_color_env_respected() {
    NO_COLOR=1 run_game 36 --color < <(lines 1 1 n A1) &&
    expect_not "$ESC["
}

SAVE_DIR="$(mktemp -d)"
trap 'rm -rf "$SAVE_DIR"' EXIT

test_save_and_load_vs_ai() {
    local save="$SAVE_DIR/vs_ai.txt"
    run_game 41 --save-file "$save" < <(lines 1 2 n A1 B1 zapisz 3 A1; all_coordinates; lines 0) &&
    expect "gra zapisana do pliku" &&
    expect "wczytano gre: Gracz vs SI (trudne)" &&
    expect "Pozycja juz byla podana!" &&
    expect "koniec gry! wygrywa:" &&
    [ -f "$save" ] && head -1 "$save" | grep -qx "STATKI_SAVE 1"
}

test_load_restores_board_state() {
    local save="$SAVE_DIR/state.txt"
    run_game 42 --save-file "$save" < <(lines 1 1 n A1 zapisz) || return 1
    local saved_board
    saved_board="$(sed -n '/^Gracz$/,/^[0-9]*$/p' "$save")"
    run_game 43 --save-file "$save" < <(lines 3 zapisz) &&
    [ "$(sed -n '/^Gracz$/,/^[0-9]*$/p' "$save")" = "$saved_board" ]
}

test_load_missing_file() {
    run_game 44 --save-file "$SAVE_DIR/missing.txt" < <(lines 3 0) &&
    expect "nie udalo sie wczytac zapisu" &&
    expect "do zobaczenia!"
}

test_load_corrupted_file() {
    local save="$SAVE_DIR/corrupted.txt"
    run_game 45 --save-file "$save" < <(lines 1 1 n zapisz) || return 1
    sed -i '6s/.*/ZZZ/' "$save"
    run_game 46 --save-file "$save" < <(lines 3 0) &&
    expect "nie udalo sie wczytac zapisu"
}

test_save_and_load_hot_seat() {
    local save="$SAVE_DIR/hot_seat.txt"
    run_game 47 --save-file "$save" < <(lines 2 Ala Ola n "" n "" "" A1 "" "" zapisz 3 "") &&
    expect "gra zapisana do pliku" &&
    expect "wczytano gre: Ala vs Ola" &&
    [ "$(count "tura gracza Ola")" -eq 2 ]
}

check "full game vs AI finishes"          test_full_game_vs_ai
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
check "smart AI beats random AI"          test_smart_ai_beats_random_ai
check "smart AI follows up hits"          test_smart_ai_follows_up_hits
check "sunk ship is marked"               test_sunk_ship_is_marked
check "no colors when output is piped"    test_no_colors_when_piped
check "colors can be forced"              test_colors_can_be_forced
check "--no-color overrides --color"      test_no_color_flag_wins
check "NO_COLOR env is respected"         test_no_color_env_respected

check "save and load vs AI"               test_save_and_load_vs_ai
check "load restores board state"         test_load_restores_board_state
check "load with missing file"            test_load_missing_file
check "load with corrupted file"          test_load_corrupted_file
check "save and load hot-seat"            test_save_and_load_hot_seat

exit $FAILED
