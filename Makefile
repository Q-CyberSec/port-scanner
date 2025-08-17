CC=gcc
CFLAGS=-Wall -pthread

all: scanner

scanner: main.o TCP.o
	$(CC) -o scanner main.o TCP.o $(CFLAGS)

main.o: src/main.c src/TCP.h
	$(CC) -c src/main.c $(CFLAGS)

TCP.o: src/TCP.c src/TCP.h
	$(CC) -c src/TCP.c $(CFLAGS)

clean:
	rm -f *.o scanner
