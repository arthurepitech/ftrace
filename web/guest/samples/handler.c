/* A signal handler: the kernel calls it, no instruction of the program does. */
#include <signal.h>
#include <unistd.h>

static void on_signal(int number)
{
    (void)number;
    write(1, "signal\n", 7);
}

void ring(void)
{
    kill(getpid(), SIGUSR1);
}

int main(void)
{
    signal(SIGUSR1, on_signal);
    ring();
    return 0;
}
