##
## EPITECH PROJECT, 2024
## ftrace
## File description:
## Builds ftrace, runs the tests, builds the web demo
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -O2
CPPFLAGS	+=	-D_GNU_SOURCE -Iinclude

include sources.mk

# The mandatory ftrace: x86-64 programs. The bonus build, which also traces
# 32-bit programs, is in bonus/.
SRC			=	$(CORE)						\
				src/abi.c					\
				src/regs_x86_64.c

NAME		=	ftrace
UNIT_TESTS	=	unit_tests
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all -g

all: $(NAME)

$(NAME): $(SRC) src/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

$(UNIT_TESTS): $(SRC) $(wildcard tests/unit/*.c)
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o $@ $^ -lcriterion

unit: $(UNIT_TESTS) fixtures
	./$(UNIT_TESTS)

fixtures:
	$(MAKE) -C tests/fixtures

golden: all fixtures
	sh tests/run_golden.sh ./$(NAME)

sanitized: fixtures
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANITIZE) -o ftrace_sanitized $(SRC) src/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANITIZE) -o unit_tests_sanitized $(SRC) \
		$(wildcard tests/unit/*.c) -lcriterion
	./unit_tests_sanitized
	sh tests/run_golden.sh ./ftrace_sanitized

# Lines and branches run by the tests of both builds, the bonus one included.
coverage: fixtures unit
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o ftrace_coverage $(SRC) src/main.c
	sh tests/run_golden.sh ./ftrace_coverage > /dev/null
	$(MAKE) -C bonus coverage
	gcovr --exclude tests/ --exclude bonus/tests/ --exclude src/syscall_table.c \
		--exclude bonus/src/syscall_table_i386.c --fail-under-line 80 \
		--fail-under-branch 80 --print-summary --txt coverage.txt

# The subject's rules, checked on both builds: the Makefile rules, the
# libraries and functions they import (functions.json). It rebuilds them.
subject:
	python3 ci/check_subject.py functions.json

bonus:
	$(MAKE) -C bonus

tests_run: unit golden sanitized
	$(MAKE) -C bonus tests_run
	$(MAKE) subject

web:
	$(MAKE) -C web

clean:
	rm -f *.gcda *.gcno
	$(MAKE) -C tests/fixtures clean
	$(MAKE) -C bonus clean

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS) ftrace_sanitized unit_tests_sanitized ftrace_coverage \
		coverage.txt functions.json
	$(MAKE) -C bonus fclean

re: fclean all

.PHONY: all unit fixtures golden sanitized coverage subject bonus tests_run web clean fclean re
