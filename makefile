ROMS=$(wildcard roms/*.gb)
SAVES=$(wildcard saves/*.sav)

GXX=g++
CXXFLAGS=-Wall -Wextra -Werror
CPP_SOURCES=$(wildcard src/*.cpp)

.PHONY: all debug clean hex_view delete_saves

all:
	mkdir -p bin
	mkdir -p saves
	mkdir -p savestates
	
	$(GXX) -I./headers -o bin/emulator_core $(CPP_SOURCES) $(CXXFLAGS) `pkg-config --cflags --libs sdl3` -D$(COLOR)

debug: 
	mkdir -p bin
	mkdir -p saves
	mkdir -p savestates

	$(GXX) -I./headers -o bin/emulator_core $(CPP_SOURCES) $(CXXFLAGS) `pkg-config --cflags --libs sdl3` -DDEBUG -D$(COLOR)

hex_view:
	mkdir -p bin
	mkdir -p bin/tools
	$(GXX) -o bin/tools/gb_to_txt src/tools/read_rom_to_txt.cpp $(CXXFLAGS)

clean:
	rm -rf bin/

delete_saves:
	rm -f $(SAVES)