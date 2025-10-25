CFLAGS=-O3 -Wall -Wextra -Wpedantic

.PHONY: all
all: main
main:  main.c look_up_tables.S   birthday_num.S -lm
	$(CC) $(CFLAGS) -o $@ $^
.PHONY: clean
clean:
	rm -f main