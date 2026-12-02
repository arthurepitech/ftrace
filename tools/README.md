# Generated table

`src/syscall_table.c` (x86-64) and `bonus/src/syscall_table_i386.c` (i386, a bonus) hold the
system call names and argument counts. They are generated from Linux 6.1, then committed:

```bash
mkdir -p /tmp/linux && cd /tmp/linux
for f in arch/x86/entry/syscalls/syscall_64.tbl arch/x86/entry/syscalls/syscall_32.tbl \
         include/linux/syscalls.h; do
  curl -fsSLO "https://raw.githubusercontent.com/torvalds/linux/v6.1/$f"
done
cd - && python3 tools/gen_syscall_table.py /tmp/linux src/syscall_table.c \
    bonus/src/syscall_table_i386.c
```
