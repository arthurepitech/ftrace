/* The example of the subject: main, my_putstr, my_putchar and write. */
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
