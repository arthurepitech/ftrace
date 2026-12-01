/* The example of the subject: main calls my_putstr, which calls my_putchar for each character. */
#include <unistd.h>

void my_putchar(char c)
{
    write(1, &c, 1);
}

void my_putstr(const char *text)
{
    while (*text != '\0')
        my_putchar(*text++);
}

int main(void)
{
    my_putstr("hi\n");
    return 0;
}
