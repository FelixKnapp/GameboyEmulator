ROMS=$(wildcard roms/*.gb)
SAVES=$(wildcard saves/*.sav)

CFLAGS=-Wall -Wextra -Werror

.PHONY: all debug clean export_saves delete_saves

all:
	mkdir -p bin
	mkdir -p saves
	mkdir -p savestates
	
	g++ -I./headers -o bin/emulator_core src/*.cpp $(CFLAGS) `pkg-config --cflags --libs sdl3`

debug: 
	mkdir -p bin
	mkdir -p saves
	mkdir -p savestates

	g++ -I./headers -o bin/emulator_core src/*.cpp $(CFLAGS) `pkg-config --cflags --libs sdl3` -DDEBUG
	
clean:
	rm -rf bin/

export_saves:


delete_saves:
	rm $(SAVES)