/* Reads memory at address 0, two calls deep: the kernel stops it with SIGSEGV. */
int read_at(volatile int *address)
{
    return *address;
}

int main(void)
{
    return read_at(0);
}
