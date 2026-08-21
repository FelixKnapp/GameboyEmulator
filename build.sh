#!/bin/bash

BUILD_PATH="/home/felix/Projects/Coding/GB_Emulator"
RETURN_PATH=`pwd`
RET="cd $RETURN_PATH"

if [[ "$1" == "--help" ]]; then
    echo "Help: "
    echo "Usage: gb build <FLAGS>"
    echo "Default Color is gray"
    echo "Color has to be in uppercase Letters otherwise it defaults to gray"
    echo ""
    echo "Valid Flags: "
    echo "-d"
    echo "-c <COLOR>"
    echo ""
    echo "Valid Colors:"
    echo "GREEN"
    echo "YELLOW"
    echo "RED"
    echo "BLUE"
    echo "NO_COLOR"
    exit 0
fi


cd $BUILD_PATH

if [ -z "$1" ]; then
    make COLOR=NO_COLOR 
    exit 0
fi

if [[ "$1" == "-d" ]]; then
    if [[ "$2" == "-c" ]]; then
        if [ -z "$3" ]; then
            echo "Usage: gb build -d -c <COLOR>"
            echo "Use --help for more info"
            $RET
            exit 1
        fi
        make COLOR=$3 debug
        $RET
        exit 0
    else
    make COLOR=NO_COLOR debug
    $RET
    exit 0
    fi
fi

if [[ "$1" == "-c" ]]; then
        if [ -z "$2" ]; then
            echo "Usage: gb build -d -c <COLOR>"
            echo "Use --help for more info"
            $RET
            exit 1
        fi
        make COLOR=$2
        $RET
        exit 0
    else
    make COLOR=NO_COLOR 
    $RET
    exit 0
fi