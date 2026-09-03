#!/bin/bash

EMULATOR_PATH=/home/felix/Projects/Coding/GB_Emulator

SELECTED_GAME=$1
SELECTED_GAME_PATH=
SEARCH_RESULTS=()
GAMES=($EMULATOR_PATH/roms/*.gb);
SELECTED_GAME_NUMBER=

GAME_NUMBER=1

PATH_PREFIX=$EMULATOR_PATH/roms/
PATH_SUFFIX=.gb

if [ -z "$SELECTED_GAME" ]; then
    echo "No Valid ROM was given"
    echo "Usage: gb <FLAG> <ROM>"
    echo "Use gb --help for more information"
    exit 1
fi

if [[ "$1" == "--help" ]]; then
    echo "Help: "
    echo "Usage: gb <FLAG> <ROM>"
    echo "Info: MBC3 is not yet implemented so Pokemon games dont work"
    echo "gui is not yet done"
    echo ""
    echo "Valid Subcommands: "
    echo "-> build"
    echo "-> gui WIP"
    echo "-> debug"
    echo ""
    echo "Valid Flags: "
    echo "--help"
    echo "-l"
    echo "-v"
    echo "-d"
    exit 0
fi

if [[ "$1" == "build" ]]; then
    $EMULATOR_PATH/build.sh $2 $3 $4
    exit 0
fi
if [[ "$1" == "gui" ]]; then
    $EMULATOR_PATH/gui.sh
    exit 0
fi
if [[ "$1" == "debug" ]]; then
    $EMULATOR_PATH/automated_debug.sh $2 $3
    exit 0
fi

if [[ "$1" == "-l" ]]; then
    echo "All Games:"
    for game in "${GAMES[@]}"; do
        [ -e "$game" ] || continue
        OUTPUT_GAME="${game#"$PATH_PREFIX"}"
        OUTPUT_GAME=${OUTPUT_GAME%"$PATH_SUFFIX"}
        echo "- ${OUTPUT_GAME}"
    done
    exit 0
fi

if [[ "$1" ==  "-d" ]]; then
    $EMULATOR_PATH/debug.sh $2
    exit 0
fi

if [[ "$1" == "-v" ]]; then
    if [ -z "$2" ]; then
        echo "No Valid ROM was given"
        echo "Usage: gb -v <ROM> <TARGET>"
        echo "Use gb -v -h for more information"
        exit 1
    fi

    if [ -z "$3" ]; then
        echo "No Valid target file was given"
        echo "Usage: gb -v <ROM> <TARGET>"
        echo "Use gb -v -h for more information"
        exit 1
    fi

    if [[ "$2" == "-h" ]]; then
        echo "Help: "
        echo "Usage: gb -v <ROM> <TARGET>"
        echo "Info: give rom file to read it into a given text file"
        exit 0
    fi

    bin/tools/gb_to_txt "$2" "$3"

    exit 0
fi

for game in "${GAMES[@]}"; do
    [ -e "$game" ] || continue

    if [[ "$game" == *"$SELECTED_GAME"* ]]; then
        SEARCH_RESULTS+=("$game")
    fi
done

if [ ${#SEARCH_RESULTS[@]} -eq 0 ]; then
    echo "Didnt find any ROM named $SELECTED_GAME"
    exit 0
else
    echo "Found ROMS"
    for matched in "${SEARCH_RESULTS[@]}"; do
        OUTPUT_GAME="${matched#"$PATH_PREFIX"}"
        OUTPUT_GAME=${OUTPUT_GAME%"$PATH_SUFFIX"}
        echo "$GAME_NUMBER - ${OUTPUT_GAME}"
        GAME_NUMBER=$((GAME_NUMBER + 1))
    done
fi    


read -p "Enter Number: " SELECTED_GAME_NUMBER

if [[ $SELECTED_GAME_NUMBER == "exit" ]]; then
    exit 0
fi

if [[ $SELECTED_GAME_NUMBER -gt ${#SEARCH_RESULTS[@]} ]]; then
    echo "Input number too high"
    exit 1
    rm 1
fi

SELECTED_GAME_PATH=${SEARCH_RESULTS[$SELECTED_GAME_NUMBER-1]}

OUTPUT_GAME="${SELECTED_GAME_PATH#"$PATH_PREFIX"}"
OUTPUT_GAME=${OUTPUT_GAME%"$PATH_SUFFIX"}

echo "Starting Emulator with ROM: $OUTPUT_GAME"

if [[ "$2" == "--auto-debug-window" ]]; then 
    echo 5 | $EMULATOR_PATH/bin/emulator_core "$SELECTED_GAME_PATH"
    exit 0
fi

$EMULATOR_PATH/bin/emulator_core "$SELECTED_GAME_PATH"