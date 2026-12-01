/* No libc: the trace only holds these functions and is the same everywhere. */
static long sys3(long number, long a, long b, long c)
{
    long result;

    __asm__ volatile ("syscall" : "=a"(result) : "a"(number), "D"(a), "S"(b),
        "d"(c) : "rcx", "r11", "memory");
    return result;
}

void print_char(char c)
{
    sys3(1, 1, (long)&c, 1);
}

int count_down(int n)
{
    if (n == 0)
        return 0;
    print_char((char)('0' + n));
    return 1 + count_down(n - 1);
}

void _start(void)
{
    int printed = count_down(2);

    print_char('\n');
    sys3(231, printed, 0, 0);
    for (;;) {
    }
}
