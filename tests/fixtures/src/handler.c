/* A signal handler runs between two calls, entered without a call instruction. */
#include <signal.h>
#include <unistd.h>

static void on_signal(int number)
{
    (void)number;
    write(1, "signal\n", 7);
}

void wait_here(void)
{
    kill(getpid(), SIGUSR1);
}

int main(void)
{
    signal(SIGUSR1, on_signal);
    wait_here();
    return 0;
}
