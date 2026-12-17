# ПОРЯДОК ЗАПУСКА (папка с main.c, game.lua и этим Makefile)
#
# Linux:     sudo apt install build-essential pkg-config libsdl3-dev liblua5.4-dev
#            make && ./program
# Windows:   mingw32-make            (пути SDL, LUO и CC ниже поправьте под себя)
#            скопируйте SDL3.dll рядом с program.exe, затем: program.exe
# Веб:       (в окне, где выполнен emsdk_env) mkdir web
#            make web LUO=C:/RKPS/lua-5.5.1/src
#            python -m http.server -d web 8000   и откройте http://localhost:8000
#
# Любой путь можно задать в командной строке: make SDL=... LUO=... CC=...

CFLAGS = -std=c11 -O2 -Wall -Wextra

ifeq ($(OS),Windows_NT)
ifeq ($(origin CC),default)
CC = C:/RKPS/mingw64/bin/gcc.exe
endif
SDL ?= C:/RKPS/SDL3-devel-3.4.18-mingw/SDL3-3.4.18/x86_64-w64-mingw32
LUO ?= C:/RKPS/lua-5.5.1/src
TARGET = program.exe
CLEAN = del /q /f program.exe
else
TARGET = program
CLEAN = rm -rf program web
CFLAGS += -DLUA_USE_POSIX
endif

# SDL3
ifdef SDL
SDL_CFLAGS = -I$(SDL)/include
SDL_LIBS = -L$(SDL)/lib -lSDL3
else
SDL_CFLAGS = $(shell pkg-config --cflags sdl3)
SDL_LIBS = $(shell pkg-config --libs sdl3)
endif

# Lua: либо исходники из папки LUO (собираются вместе с игрой), либо системная библиотека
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
	$(if $(LUO),,$(error Для веб-версии укажите исходники Lua: make web LUO=путь/к/lua/src))
	emcc -O2 -w main.c $(LUA_SRC) -I$(LUO) --use-port=sdl3 --preload-file game.lua -o web/index.html

clean:
	$(CLEAN)

.PHONY: all web clean
