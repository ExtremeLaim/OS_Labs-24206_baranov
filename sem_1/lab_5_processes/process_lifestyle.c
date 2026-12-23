#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int global_var = 100;

int main(void) 
{
    int local_var = 42;

    printf("--- Parent process (before fork) ---\n");
    printf("Parent PID: %d\n\n", getpid());

    printf("global_var: address=%p, content=%d\n", (void*)&global_var, global_var);
    printf("local_var:  address=%p, content=%d\n", (void*)&local_var,  local_var);

    pid_t pid = fork();
    if (pid < 0) 
    {
        perror("fork");
        exit(1);
    }

    if (pid == 0)
    {
        printf("--- Child process (after fork) ---\n");

        printf("PID (child):    %d\n", getpid());
        printf("PPID (parent):  %d\n", getppid());

        printf("Before changes in child process:\n");
        printf("global_var: address=%p, content=%d\n", (void*)&global_var, global_var);
        printf("local_var:  address=%p, content=%d\n", (void*)&local_var,  local_var);

        global_var = 666;
        local_var  = 777;
        printf("After changes in child process:\n");
        printf("global_var: address=%p, content=%d\n", (void*)&global_var, global_var);
        printf("local_var:  address=%p, content=%d\n", (void*)&local_var,  local_var);

        exit(5);
    }

    printf("--- Parent process (after fork) ---\n");
    printf("global_var: address=%p, content=%d\n", (void*)&global_var, global_var);
    printf("local_var:  address=%p, content=%d\n", (void*)&local_var,  local_var);

    printf("Parent slept 30 seconds...\n");
    printf("Check the procfs: cat /proc/%d/status\n\n", pid);
    sleep(30);

    int status;
    pid_t child_pid = waitpid(pid, &status, 0);
    printf("--- Results of ending child process (pid=%d) ---\n", child_pid);

    if (WIFEXITED(status)) 
    {
        printf("Exit code: %d\n", WEXITSTATUS(status));
    } 
    else if (WIFSIGNALED(status)) 
    {
        printf("Exit with signal: %d\n", WTERMSIG(status));
    } 
    else if (WIFSTOPPED(status)) 
    {
        printf("Stoped by signal: %d\n", WSTOPSIG(status));
    }

    return 0;
}