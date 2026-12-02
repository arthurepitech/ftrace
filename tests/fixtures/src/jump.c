/* longjmp leaves two functions without their ret. */
#include <setjmp.h>

static jmp_buf back;

void deepest(void)
{
    longjmp(back, 1);
}

void deeper(void)
{
    deepest();
}

int main(void)
{
    if (setjmp(back) == 0)
        deeper();
    return 0;
}
