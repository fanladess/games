CFLAGS = -std=c11 -O2 -Wall -Wextra

ifeq ($(OS),Windows_NT)
PLATFORM = windows
else
PLATFORM = linux
endif

ifeq ($(PLATFORM),WEB)
emcc -O2 -w main.c C:\lua\onelua.c -DMAKE_LIB -IC:\lua --use-port=sdl3 --preload-file game.lua -o web\index.html
%EMSDK_PYTHON% -m http.server -d web 8000
endif

ifeq ($(PLATFORM),windows)
ifeq ($(origin CC),default)
CC = C:/RKPS/mingw64/bin/gcc.exe
endif
SDL ?= C:/RKPS/SDL3-devel-3.4.18-mingw/SDL3-3.4.18/x86_64-w64-mingw32
LUO ?= C:/RKPS/lua-5.5.1/src
TARGET = program.exe
CLEAN = del /q /f program.exe
endif

ifeq ($(PLATFORM),linux)
TARGET = program
CLEAN = rm -rf program web
CFLAGS += -DLUA_USE_POSIX
sudo apt update
sudo apt install libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev libsdl2-ttf-dev
sudo dnf install SDL2-devel SDL2_image-devel SDL2_mixer-devel SDL2_ttf-devel
sudo pacman -S sdl2 sdl2_image sdl2_mixer sdl2_ttf
gcc main.c $(sdl2-config --cflags --libs) -o app
endif

ifdef SDL
SDL_CFLAGS = -I$(SDL)/include
SDL_LIBS = -L$(SDL)/lib -lSDL3
else
SDL_CFLAGS = $(shell pkg-config --cflags sdl3)
SDL_LIBS = $(shell pkg-config --libs sdl3)
endif

ifdef LUO
LUA_SRC = $(filter-out $(LUO)/lua.c $(LUO)/luac.c $(LUO)/onelua.c $(LUO)/ltests.c,$(wildcard $(LUO)/*.c))
LUA_CFLAGS = -I$(LUO)
LUA_LIBS =
else
LUA_PKG := $(shell pkg-config --exists lua5.4 && echo lua5.4 || echo lua)
LUA_SRC =
LUA_CFLAGS = $(shell pkg-config --cflags $(LUA_PKG))
LUA_LIBS = $(shell pkg-config --libs $(LUA_PKG))
endif

all: $(TARGET)

$(TARGET): main.c game.lua
	$(CC) main.c $(LUA_SRC) -o $@ $(CFLAGS) $(SDL_CFLAGS) $(LUA_CFLAGS) $(LDFLAGS) $(SDL_LIBS) $(LUA_LIBS) -lm

web: main.c game.lua
	$(if $(LUO),,$(error Укажите исходники Lua: make web LUO=путь/к/lua/src))
	emcc -O2 -w main.c $(LUA_SRC) -I$(LUO) --use-port=sdl3 --preload-file game.lua -o web/index.js

clean:
	$(CLEAN)

.PHONY: all web clean
