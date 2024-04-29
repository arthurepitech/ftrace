##
## EPITECH PROJECT, 2024
## ftrace
## File description:
## Builds the programs the tests trace
##

CC			?=	cc
CFLAGS		=	-O0 -g0 -fno-stack-protector -Wall -Wextra

PROGRAMS	=	putstr calls handler jump
BIN			=	bin

all: $(PROGRAMS:%=$(BIN)/%) $(PROGRAMS:%=$(BIN)/%_static) \
	$(BIN)/putstr_stripped $(BIN)/nolibc $(BIN)/putstr32_static

$(BIN):
	mkdir -p $(BIN)

$(BIN)/%: src/%.c | $(BIN)
	$(CC) $(CFLAGS) -o $@ $<

$(BIN)/%_static: src/%.c | $(BIN)
	$(CC) $(CFLAGS) -static -no-pie -o $@ $<

$(BIN)/putstr_stripped: $(BIN)/putstr
	strip -o $@ $<

# Committed, never rebuilt: the golden traces depend on its exact bytes.
# Remove it to build it again from src/nolibc.c.
$(BIN)/nolibc: | $(BIN)
	$(CC) $(CFLAGS) -static -no-pie -nostdlib -o $@ src/nolibc.c


$(BIN)/putstr32_static: src/putstr.c | $(BIN)
	$(CC) $(CFLAGS) -m32 -static -no-pie -o $@ $<

clean:
	find $(BIN) -type f ! -name nolibc -delete 2>/dev/null || true

.PHONY: all clean
