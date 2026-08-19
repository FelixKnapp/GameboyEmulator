#!/bin/bash

DEBUG_FILE_NAME="debug/debug_output.txt"

UNIMPLEMENTED_OPCODES=$(grep "unknown" "$DEBUG_FILE_NAME")

echo "$UNIMPLEMENTED_OPCODES"
exit 0