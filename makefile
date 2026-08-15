ROMS=$(wildcard roms/*.gb)

CFLAGS=-Wall -Wextra -Werror

.PHONY: all debug run clean

all:
	mkdir -p bin
	
	g++ -I./headers	-o bin/rom_finder libraries/roms.cpp 
	g++ -I./headers -o bin/emulator_core src/main.cpp $(CFLAGS) `pkg-config --cflags --libs sdl3`

debug: 
	mkdir -p bin

	g++ -I./headers	-o bin/rom_finder libraries/roms.cpp 
	g++ -I./headers -o bin/emulator_core src/main.cpp $(CFLAGS) `pkg-config --cflags --libs sdl3` -DDEBUG

run: 
	bin/rom_finder $(ROMS)
	bin/emulator_core
	
clean:
	rm -rf bin/