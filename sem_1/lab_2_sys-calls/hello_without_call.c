#include <unistd.h>
#include <sys/syscall.h>
#include <string.h>

long write_without_call(const char* string)
{
    long ret;
	long len = strlen(string);

    __asm__ volatile (
        "syscall\n"
        : "=a"(ret)
        : "a"(SYS_write),
          "D"(1),
          "S"(string),
          "d"(len)
        : "rcx", "r11", "memory"
    );

    return ret;
}

int main(void)
{
	write_without_call("Hello world\n");
	
	return 0;
}
