CC ?= cc
CFLAGS ?= -std=c99 -O2 -Wall -Wextra
CORE = core/vm.c core/game.c
HDR = core/vm.h core/game.h core/pong_fs.h
EXE =
ifeq ($(OS),Windows_NT)
EXE = .exe
endif

all: pong$(EXE)

core/pong_fs.h: logic/pong.fs
	xxd -i $< > $@

pong$(EXE): $(CORE) platform/term.c $(HDR)
	$(CC) $(CFLAGS) $(LDFLAGS) $(CORE) platform/term.c -o $@

test: $(CORE) tests/test.c $(HDR)
	$(CC) $(CFLAGS) $(LDFLAGS) $(CORE) tests/test.c -o test_runner$(EXE)
	$(RUN) ./test_runner$(EXE)

fuzz: core/vm.c tests/fuzz.c
	clang -g -O1 -fsanitize=fuzzer,address,undefined core/vm.c tests/fuzz.c -o fuzzer
	./fuzzer -max_total_time=60

web: $(CORE) platform/web.c $(HDR)
	emcc -O2 $(CORE) platform/web.c -sMODULARIZE -sEXPORT_NAME=createPong -sEXPORTED_RUNTIME_METHODS=ccall -o web/pong.js

clean:
	rm -f pong pong.exe test_runner test_runner.exe fuzzer core/pong_fs.h web/pong.js web/pong.wasm

.PHONY: all test fuzz web clean
