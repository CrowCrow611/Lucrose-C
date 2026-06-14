CC = gcc
CFLAGS = -Wall -Wextra -g $(shell sdl2-config --cflags)
LIBS = $(shell sdl2-config --libs) -lSDL2_ttf
SRC = src/main.c src/lexer.c src/parser.c src/display.c src/display_sdl.c src/error.c
OUT = lcr

all:
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LIBS)

clean:
	rm -f $(OUT)
