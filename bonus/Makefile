##
## EPITECH PROJECT, 2024
## ftrace
## File description:
## The bonus build: ftrace for 32-bit (i386) programs too
##

CC			?=	cc
CFLAGS		+=	-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wformat=2 -O2
CPPFLAGS	+=	-D_GNU_SOURCE -I../include

include ../sources.mk

# The registers are those of x86-64, or of i386 when ftrace is built for i386.
ifeq ($(shell echo __x86_64__ | $(CC) -E -P -x c - 2>/dev/null | tr -d ' '),1)
REGS		=	../src/regs_x86_64.c
else
REGS		=	src/regs_i386.c
endif

SRC			=	$(addprefix ../,$(CORE))	\
				$(REGS)						\
				src/abi.c					\
				src/syscall_table_i386.c

# The unit tests of ../tests/unit that hold for both builds, and these.
SHARED_TESTS =	../tests/unit/test_buffer.c		\
				../tests/unit/test_elf_header.c	\
				../tests/unit/test_frames.c		\
				../tests/unit/test_modules.c	\
				../tests/unit/test_options.c	\
				../tests/unit/test_process.c	\
				../tests/unit/test_report.c		\
				../tests/unit/test_robustness.c	\
				../tests/unit/test_symbols.c	\
				../tests/unit/test_syscall_table.c

NAME		=	ftrace
UNIT_TESTS	=	unit_tests
SANITIZE	=	-fsanitize=address,undefined -fno-sanitize-recover=all -g

all: $(NAME)

$(NAME): $(SRC) ../src/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) -o $@ $^

$(UNIT_TESTS): $(SRC) $(SHARED_TESTS) $(wildcard tests/unit/*.c)
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o $@ $^ -lcriterion

# The shared unit tests read the fixtures from the repository root.
unit: $(UNIT_TESTS) fixtures
	cd .. && bonus/$(UNIT_TESTS)

fixtures:
	$(MAKE) -C ../tests/fixtures

golden: all fixtures
	sh ../tests/run_golden.sh ./$(NAME) --with-32-bit

sanitized: fixtures
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANITIZE) -o ftrace_sanitized $(SRC) ../src/main.c
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SANITIZE) -o unit_tests_sanitized $(SRC) \
		$(SHARED_TESTS) $(wildcard tests/unit/*.c) -lcriterion
	cd .. && bonus/unit_tests_sanitized
	sh ../tests/run_golden.sh ./ftrace_sanitized --with-32-bit

# Run by the coverage rule of ../Makefile, which reports both builds together.
coverage: fixtures unit
	$(CC) $(CFLAGS) $(CPPFLAGS) --coverage -o ftrace_coverage $(SRC) ../src/main.c
	sh ../tests/run_golden.sh ./ftrace_coverage --with-32-bit > /dev/null

tests_run: unit golden sanitized

clean:
	rm -f *.gcda *.gcno

fclean: clean
	rm -f $(NAME) $(UNIT_TESTS) ftrace_sanitized unit_tests_sanitized ftrace_coverage

re: fclean all

.PHONY: all unit fixtures golden sanitized coverage tests_run clean fclean re
