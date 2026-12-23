#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>

int main(void) 
{
    printf("Parent PID: %d\n", getpid());

    pid_t pid = fork();
    if (pid < 0) 
    { 
        perror("fork"); 
        exit(1); 
    }

    if (pid == 0)
    {
        sleep(2);
        printf("Child (PID=%d): new PPID=%d\n", getpid(), getppid());
        printf("Child life 10 sec.\n");
        printf("Run: ps -o pid,ppid,stat,comm aux | grep process_adopt\n\n");
        sleep(10);
        printf("Child process ending...\n");
        exit(0);
    }

    printf("Parent ending. Don't wait child process.\n");
    printf("Child (PID=%d)\n", pid);

    exit(0);
}