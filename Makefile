all : main

main: main.o mem_pool.o
	$(CC) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf main main.o mem_pool.o

