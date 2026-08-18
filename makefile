ROMS=$(wildcard roms/*.gb)
SAVES=$(wildcard saves/*.sav)

CFLAGS=-Wall -Wextra -Werror

CPP_SOURCES=src/*.cpp

.PHONY: all debug clean hex_view delete_saves

all:
	mkdir -p bin
	mkdir -p saves
	mkdir -p savestates
	
	g++ -I./headers -o bin/emulator_core $(CPP_SOURCES) $(CFLAGS) `pkg-config --cflags --libs sdl3`

debug: 
	mkdir -p bin
	mkdir -p saves
	mkdir -p savestates

	g++ -I./headers -o bin/emulator_core $(CPP_SOURCES) $(CFLAGS) `pkg-config --cflags --libs sdl3` -DDEBUG

hex_view:
	mkdir -p bin
	mkdir -p bin/tools
	g++ -o bin/tools/gb_to_txt src/tools/read_rom_to_txt.cpp $(CFLAGS)

clean:
	rm -rf bin/

delete_saves:
	rm $(SAVES)