#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>

#define PAGE_SIZE 4096
#define COUNT     (PAGE_SIZE / sizeof(unsigned int))
#define ITERS     5

int main(void)
{
    unsigned int *buf = mmap(NULL, PAGE_SIZE,
                             PROT_READ | PROT_WRITE,
                             MAP_SHARED | MAP_ANONYMOUS,
                             -1, 0);
    if (buf == MAP_FAILED) 
    { 
        perror("mmap"); 
        return 1; 
    }

    pid_t pid = fork();
    if (pid < 0) 
    { 
        perror("fork"); 
        return 1; 
    }

    if (pid == 0) 
    {
        unsigned int val = 0;
        while (1) 
        {
            for (size_t i = 0; i < COUNT; i++) 
            {
                buf[i] = val++;
            }
        }
    } 
    else 
    {
        size_t errors = 0;
        for (int iter = 0; iter < ITERS; iter++) 
        {
            unsigned int prev = buf[0];
            for (size_t i = 1; i < COUNT; i++) 
            {
                unsigned int cur = buf[i];
                if (cur != prev + 1) 
                {
                    printf("Error! waited: %u, getted: %u (index: %zu)\n", prev + 1, cur, i);
                    errors++;
                }
                prev = cur;
            }
        }
        printf("Errors count: %zu\n", errors);
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        munmap(buf, PAGE_SIZE);
    }
    
    return 0;
}