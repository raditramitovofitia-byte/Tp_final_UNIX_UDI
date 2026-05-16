CC=gcc
CFLAGS=-Wall -Wextra -pthread

SRC=src/server_select.c
OUT=server_select

all:
	$(CC) $(CFLAGS) $(SRC) -o $(OUT)

clean:
	rm -f $(OUT)