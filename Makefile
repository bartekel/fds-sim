CC      ?= cc
CFLAGS  ?= -std=c99 -Wall -Wextra -O2

all: fdsasm fds-sim prog/fds.img

fdsasm: src/asm.c src/image.c src/image.h src/isa.h
	$(CC) $(CFLAGS) -o $@ src/asm.c src/image.c

fds-sim: src/main.c src/cpu.c src/ground.c src/image.c src/*.h
	$(CC) $(CFLAGS) -o $@ src/main.c src/cpu.c src/ground.c src/image.c

prog/fds.img: prog/fds.asm fdsasm
	./fdsasm prog/fds.asm prog/fds.img

test: all
	@for s in scenarios/*.txt; do \
	  echo "== $$s"; ./fds-sim prog/fds.img $$s > /tmp/fds-test.out || exit 1; \
	  grep ">> carrier" /tmp/fds-test.out | tail -1 | grep -q "frame sync: YES.*checksum errors: 0 " \
	    || { echo "FAIL: $$s did not end with a healthy link"; exit 1; }; \
	done; echo "all scenarios OK"

web: prog/fds.img
	python3 web/build.py

clean:
	rm -f fdsasm fds-sim prog/fds.img

.PHONY: all test clean web
