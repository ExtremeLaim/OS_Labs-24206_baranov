#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[])
{
    printf("Hello world before exec\n");
    printf("PID: %d\n", getpid());
    fflush(stdout);

    sleep(15);

    execv("/proc/self/exe", &argv[0]);

    printf("Hello world after exec\n");
    fflush(stdout);

    return 0;
}