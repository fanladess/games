CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
CORE = core/script.cpp core/game.cpp
HDR = core/script.hpp core/game.h core/pong_lua.h
EXE =
ifeq ($(OS),Windows_NT)
EXE = .exe
LDFLAGS += -static
endif

all: pong$(EXE)

core/pong_lua.h: logic/pong.lua
	xxd -i $< > $@

pong$(EXE): $(CORE) platform/term.cpp $(HDR)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(CORE) platform/term.cpp -o $@

test: $(CORE) tests/test.cpp $(HDR)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(CORE) tests/test.cpp -o test_runner$(EXE)
	$(RUN) ./test_runner$(EXE)

fuzz: core/script.cpp tests/fuzz.cpp
	clang++ -std=c++17 -g -O1 -fsanitize=fuzzer,address,undefined core/script.cpp tests/fuzz.cpp -o fuzzer
	./fuzzer -max_total_time=60

web: $(CORE) platform/web.cpp $(HDR)
	em++ -std=c++17 -fexceptions -O2 $(CORE) platform/web.cpp -sMODULARIZE -sEXPORT_NAME=createPong -sEXPORTED_RUNTIME_METHODS=ccall -o web/pong.js

clean:
	rm -f pong pong.exe test_runner test_runner.exe fuzzer core/pong_lua.h web/pong.js web/pong.wasm

.PHONY: all test fuzz web clean
