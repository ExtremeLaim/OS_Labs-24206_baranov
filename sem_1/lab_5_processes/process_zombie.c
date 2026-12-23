#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int global_var = 100;

int main(void) 
{
    int local_var = 42;

    printf("Parent PID: %d\n", getpid());

    pid_t pid = fork();
    if (pid < 0) 
    { 
        perror("fork"); 
        exit(1); 
    }

    if (pid == 0) 
    {
        printf("Child (pid=%d) ending with exit code 5...\n", getpid());
        exit(5);
    }

    printf("Parent sleeping 30 sec. Don't calling wait(). Child is zombie now.\n");
    printf("Run: ps -o pid,ppid,stat,comm | grep process_zombie\n");
    printf("Run: cat /proc/%d/status  (while zombie is alive)\n\n", pid);
    sleep(30);

    int status;
    pid_t child = waitpid(pid, &status, 0);
    if (WIFEXITED(status))
    {
        printf("Zombie is killed. Child exit code: %d\n", WEXITSTATUS(status));
    }

    return 0;
}