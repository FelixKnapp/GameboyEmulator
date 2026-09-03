#!/bin/bash
EMULATOR_PATH=/home/felix/Projects/Coding/GB_Emulator

MAKE_COLOR=NO_COLOR

if [[ "$1" == "--help" ]]; then
    echo "Help: "
    echo "Usage: gb debug <FLAG>"
    echo "Automated debug with fixed parameters:"
    echo "-> Game: The Legend of Zelda: Links Awakening German"
    echo "-> Colour: Default, but can be changed with -c flag"
    echo "-> Scale: 5"
    echo ""
    echo "Flags: "
    echo "-c"
    exit 0
fi

if [[ "$1" == "-c" ]]; then
    if [[ -z "$2" ]]; then
        echo "No color given, aborting debugging Session"
        exit 1
    fi
    if [[ "$2" == "--help" ]]; then
        echo "Valid Colours:"
        echo "GREEN"
        echo "RED"
        echo "BLUE"
        echo "YELLOW"
        echo "INFO: If No valid colour is given, program will default to default Colour"
        exit 0
    fi
    MAKE_COLOR=$2
fi
make COLOR=$MAKE_COLOR debug
echo ""
EXIT_CODE=$?
if [ $EXIT_CODE -ne 0 ]; then
    echo "COMPILER ERROR! Aborting Debugging Session!"
    exit 1
fi
echo 1 | $EMULATOR_PATH/run.sh Ger --auto-debug-window
echo ""
$EMULATOR_PATH/run.sh -d
