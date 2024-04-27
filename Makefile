##
## EPITECH PROJECT, 2024
## ftrace
## File description:
## Makefile
##

NAME        = 	ftrace
TEST_NAME   =	unit_tests

MAIN        =	src/main.c

SRC         = 	src/my_ftrace.c 				\
				src/start_tracing.c				\
				src/handle_syscall.c			\

TEST_SRC	=	tests/tests.c

OBJ         =	$(SRC:.c=.o) 	\
            	$(MAIN:.c=.o)	\

COV_DIR     = 	tests/gcovr
TEST_FLAGS  = 	-Wall -Wextra --coverage -lcriterion -I./include
GCOVR_FLAGS = 	--exclude tests/ --sort-uncovered --print-summary

all:    $(NAME)

$(NAME): $(OBJ)
	cc -o $(NAME) $(OBJ) -I./include -lelf

%.o: %.c
	cc -g3 -W -Wall -Wextra -o $@ -c $< -I./include

clean:
	rm -rf *.dSYM
	rm -f *.gcda
	rm -f *.gcno
	rm -f $(OBJ)

fclean:	clean
	rm -f $(NAME)
	rm -f $(TEST_NAME)
	rm -rf $(COV_DIR)

re:	fclean all

tests_run:
	make clean
	cc -o $(TEST_NAME) $(SRC) $(TEST_SRC) $(TEST_FLAGS)
	./$(TEST_NAME)

gcovr:	tests_run
	rm -rf $(COV_DIR)/coverage.*
	mkdir -p $(COV_DIR)
	gcovr $(GCOVR_FLAGS) --html --html-details -o $(COV_DIR)/coverage.html
	make clean

.PHONY: all clean fclean re tests_run gcovr
