ROMS=$(wildcard roms/*.gb)

CFLAGS=-Wall -Wextra -Werror

.PHONY: all debug clean

all:
	mkdir -p bin
	
	g++ -I./headers	-o bin/rom_finder libraries/roms.cpp 
	g++ -I./headers -o bin/emulator_core src/main.cpp $(CFLAGS) `pkg-config --cflags --libs sdl3`
	bin/rom_finder $(ROMS)

debug: 
	mkdir -p bin

	g++ -I./headers	-o bin/rom_finder libraries/roms.cpp 
	g++ -I./headers -o bin/emulator_core src/main.cpp $(CFLAGS) `pkg-config --cflags --libs sdl3` -DDEBUG
	bin/rom_finder $(ROMS)
	
clean:
	rm -rf bin/