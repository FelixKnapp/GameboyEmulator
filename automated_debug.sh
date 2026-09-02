#!/bin/bash
EMULATOR_PATH=/home/felix/Projects/Coding/GB_Emulator

if [[ "$1" == "--help" ]]; then
    echo "Help: "
    echo "Usage: gb debug"
    echo "Automated debug with fixed parameters:"
    echo "-> Game: The Legend of Zelda: Links Awakening German"
    echo "-> Colour: Default"
    echo "-> Scale: 5"
    exit 0
fi

make COLOR=NO_COLOR debug
echo ""
echo 1 | $EMULATOR_PATH/run.sh Ger --auto-debug-window
echo ""
$EMULATOR_PATH/run.sh -d
