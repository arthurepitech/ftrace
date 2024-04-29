/* Recursion, a static function, a call through a pointer, library calls. */
#include <stdio.h>
#include <string.h>

static int square(int value)
{
    return value * value;
}

int factorial(int n)
{
    return n <= 1 ? 1 : n * factorial(n - 1);
}

int apply(int (*function)(int), int value)
{
    return function(value);
}

int main(int argc, char **argv)
{
    int total = factorial(3) + apply(square, 4);

    (void)argv;
    printf("total %d, length %zu\n", total, strlen("ftrace") + (size_t)argc);
    return 0;
}
