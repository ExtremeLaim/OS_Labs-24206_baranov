#include <stdio.h>
#include <sys/syscall.h>
#include <unistd.h>

long write_call(char* string)
{
	long result = syscall(SYS_write, 1, string, 13);
	
	return result;
}

int main(void)
{
	write_call("Hello world\n");
	
	return 0;
}
