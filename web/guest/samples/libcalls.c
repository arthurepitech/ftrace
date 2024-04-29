/* Calls into the C library, loaded at run time: strlen and printf come from libc.so. */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    (void)argc;
    printf("%s is %zu characters long\n", argv[0], strlen(argv[0]));
    return 0;
}
