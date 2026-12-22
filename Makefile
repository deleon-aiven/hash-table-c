CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g

ht: main.o hash_table.o
	$(CC) $(CFLAGS) -o ht main.o hash_table.o

main.o: main.c hash_table.h
	$(CC) $(CFLAGS) -c main.c

hash_table.o: hash_table.c hash_table.h
	$(CC) $(CFLAGS) -c hash_table.c

run: ht
	./ht

# Run this every time. You want: "All heap blocks were freed" and "0 errors".
check: ht
	valgrind --leak-check=full --error-exitcode=1 ./ht

clean:
	rm -f ht *.o
