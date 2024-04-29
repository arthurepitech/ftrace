/* A recursive function, a call through a pointer and a private (static) function. */
#include <unistd.h>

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

int main(void)
{
    int total = factorial(3) + apply(square, 4);

    return total == 22 ? 0 : 1;
}
