#!/bin/bash

DEBUG_FILE_NAME="/home/felix/Projects/Coding/GB_Emulator/debug/debug_output.txt"

if [[ "$1" == "--help" ]]; then
    echo "Help: "
    echo "Usage: gb -d <search>"
    echo "Info: Enter nothing to search for unknown opcodes"
    echo "Info: -f Flag planned, but currently readss from $DEBUG_FILE_NAME"
    exit 0
fi

if [ -z "$1" ]; then
    UNIMPLEMENTED_OPCODES=$(grep "unknown" "$DEBUG_FILE_NAME")
    echo "Unimplemented opcodes: "
else
    UNIMPLEMENTED_OPCODES=$(grep "$1" "$DEBUG_FILE_NAME")
fi


echo "$UNIMPLEMENTED_OPCODES"
exit 0
