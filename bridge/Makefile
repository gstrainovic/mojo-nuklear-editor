CC      = gcc
CFLAGS  = -shared -fPIC -O2 -Wall $(shell pkg-config --cflags sdl3)
LDFLAGS = $(shell pkg-config --libs sdl3) -lm

TARGET  = libnk_bridge.so
SRC     = nk_bridge.c

$(TARGET): $(SRC) nk_bridge.h
	$(CC) $(CFLAGS) -o $@ $(SRC) $(LDFLAGS)

clean:
	rm -f $(TARGET)

test: test_bridge
	./test_bridge

test_bridge: test_bridge.c $(TARGET)
	$(CC) -O2 -o $@ test_bridge.c -L. -lnk_bridge $(shell pkg-config --cflags sdl3) -Wl,-rpath,'$$ORIGIN'

.PHONY: clean test
