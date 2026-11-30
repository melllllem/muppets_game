CFLAGS = -lraylib

ifeq ($(DEBUG),true)
	CFLAGS += -fsanitize=address,undefined
else
	CFLAGS += -O3
endif

build-full: clean init build
run-full: clean init run

clean:
	-rm -r build

init:
	mkdir build
	cp -r res build

run: build-exe
	cd build && ./puppets

build-exe: main.c puppets.c puppets.h
	$(CC) puppets.c main.c -o build/puppets $(CFLAGS) $(FLAGS)
