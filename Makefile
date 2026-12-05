CC = gcc
CFLAGS = -g -Wall


p2: p2.c start.o path.o listasimple.o fichabiertos.o memoria.o cadenas.o segundoplano.o
	$(CC) -o p2 $(CFLAGS) p2.c start.o path.o listasimple.o fichabiertos.o memoria.o cadenas.o segundoplano.o

start.o: start.c start.h path.h memoria.h cadenas.h segundoplano.h
	$(CC) -c $(CFLAGS) start.c

segundoplano.o: segundoplano.c segundoplano.h
	$(CC) -c $(CFLAGS) segundoplano.c

cadenas.o: cadenas.c cadenas.h
	$(CC) -c $(CFLAGS) cadenas.c

fichabiertos.o: fichabiertos.c fichabiertos.h
	$(CC) -c $(CFLAGS) fichabiertos.c

path.o: path.c path.h listasimple.h
	$(CC) -c $(CFLAGS) path.c

listasimple.o: listasimple.c listasimple.h
	$(CC) -c $(CFLAGS) listasimple.c

memoria.o: memoria.c memoria.h
	$(CC) -c $(CFLAGS) memoria.c

clean:
	rm p2 *.o

valgrind: p2
	valgrind --leak-check=full --show-reachable=yes ./p2