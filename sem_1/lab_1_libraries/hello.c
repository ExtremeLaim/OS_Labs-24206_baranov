#include <stdio.h>

int GLOBAL_BSS;
int GLOBAL_DATA = 10;
const int GLOBAL_RODATA = 100;

int main(void)
{
	static int GLOBAL_BSS_STATIC;
	static int GLOBAL_DATA_STATIC = 50;
	static const int GLOBAL_RODATA_STATIC = 200;

	int LOCAL_BSS;
	int LOCAL_DATA = 10;
	const int LOCAL_RODATA = 10;

	printf("Hello world\n");
	
	return 0;
}
