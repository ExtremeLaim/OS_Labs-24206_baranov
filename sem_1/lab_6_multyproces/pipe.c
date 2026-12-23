#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <errno.h>

#define PIPE_NUMS  1024

static void part_one(void)
{
    puts("=== Part 1: pipe unsigned int ===");

    int fd[2];
    if (pipe(fd) < 0) 
    { 
        perror("pipe"); 
        exit(1); 
    }

    pid_t pid = fork();
    if (pid < 0) 
    { 
        perror("fork"); 
        exit(1); 
    }

    if (pid == 0) 
    {
        close(fd[1]);

        unsigned int prev, cur;
        size_t errors = 0;

        if (read(fd[0], &prev, sizeof(prev)) != (ssize_t)sizeof(prev)) 
        {
            perror("read first"); 
            exit(1);
        }

        for (unsigned int i = 1; i < PIPE_NUMS; i++) 
        {
            ssize_t n = read(fd[0], &cur, sizeof(cur));
            if (n == 0) 
            {
                break;
            }
            if (n < 0) 
            { 
                perror("read"); 
                break; 
            }

            if (cur != prev + 1) 
            {
                printf("Error! waited: %u, getted: %u (index: %u)\n", prev + 1, cur, i);
                errors++;
            }
            prev = cur;
        }

        printf("Errors count: %zu\n", errors);
        close(fd[0]);
        exit(0);
    }

    close(fd[0]);

    for (unsigned int i = 0; i < PIPE_NUMS; i++) 
    {
        if (write(fd[1], &i, sizeof(i)) != (ssize_t)sizeof(i)) 
        {
            perror("write"); 
            break;
        }
    }
    close(fd[1]);
    waitpid(pid, NULL, 0);
    fprintf(stderr, "The end of Part 1\n\n");
}

static void part_two(void)
{
    puts("=== Part 2: stdout parent -> stdin child ===");
    fflush(stdout);

    int fd[2];
    if (pipe(fd) < 0) 
    { 
        perror("pipe"); 
        exit(1); 
    }

    pid_t pid = fork();
    if (pid < 0) 
    { 
        perror("fork"); 
        exit(1); 
    }

    if (pid == 0) 
    {
        close(fd[1]);
        dup2(fd[0], STDIN_FILENO);
        close(fd[0]);

        char line[256];
        printf("[child pid=%d] Waiting stdin...\n", getpid());
        fflush(stdout);
        while (fgets(line, sizeof(line), stdin)) 
        {
            printf("[child] Get message: \"%s\"\n", line);
            fflush(stdout);
        }

        exit(0);
    }

    close(fd[0]);
    dup2(fd[1], STDOUT_FILENO);
    close(fd[1]);

    printf("Hi from parent!\n");
    printf("Mi PID is %d.\n", getpid());
    printf("And ypurs?\n");
    fflush(stdout);

    fclose(stdout);

    waitpid(pid, NULL, 0);
    fprintf(stderr, "The end of Part 2\n\n");
}

int main(void)
{
    part_one();
    part_two();

    return 0;
}