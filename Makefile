.PHONY: run build

build: cscr.c lib/libcargs.so inc/cargs.h
	gcc -ggdb -o cscr cscr.c -Llib -lcargs

run: build
	./cscr cscr.c cscr -Llib -lcargs -- cscr.c cscr -Llib -lcargs -- chungus

clean:
	rm -rf cscr inc lib
	mkdir -p lib
	mkdir -p inc
	cp ../cargs/release/libcargs.so lib/libcargs.so
	cp ../cargs/cargs.h inc/cargs.h
