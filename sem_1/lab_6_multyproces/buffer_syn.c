#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>

#define PAGE_SIZE 4096
#define COUNT     (PAGE_SIZE / sizeof(unsigned int))
#define ROUNDS    8

typedef struct {
    unsigned int buf[COUNT];
    int writer_done;
    int reader_done;
} Shared;

static volatile sig_atomic_t got_usr1 = 0;
static volatile sig_atomic_t got_usr2 = 0;
static volatile sig_atomic_t got_int  = 0;

static void on_usr1(int s) { (void)s; got_usr1 = 1; }
static void on_usr2(int s) { (void)s; got_usr2 = 1; }
static void on_int (int s) { (void)s; got_int  = 1; }

static int wait_for(volatile sig_atomic_t *flag)
{
    while (!*flag) 
    {
        if (got_int) 
        {
            return -1;
        }
        pause();
    }
    *flag = 0;

    return 0;
}

int main(void)
{
    Shared *sh = mmap(NULL, sizeof(Shared),
                      PROT_READ | PROT_WRITE,
                      MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (sh == MAP_FAILED) 
    { 
        perror("mmap"); 
        return 1; 
    }

    struct sigaction sa = {0};
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = on_usr1; 
    sigaction(SIGUSR1, &sa, NULL);
    sa.sa_handler = on_usr2; 
    sigaction(SIGUSR2, &sa, NULL);
    sa.sa_handler = on_int;  
    sigaction(SIGINT,  &sa, NULL);

    pid_t child = fork();
    if (child < 0) 
    { 
        perror("fork"); 
        return 1; 
    }

    if (child > 0) {
        printf("[writer] writer pid=%d, reader pid=%d\n", getpid(), child);

        unsigned int val = 0;

        for (int round = 0; round < ROUNDS; round++) 
        {
            for (size_t i = 0; i < COUNT; i++)
            {
                sh->buf[i] = val++;
            }
            kill(child, SIGUSR1);

            if (wait_for(&got_usr2) < 0)
            {
                printf("[writer] Get SIGINT => exiting.\n");
                sh->writer_done = 1;
                kill(child, SIGUSR1);
                waitpid(child, NULL, 0);

                munmap(sh, sizeof(Shared));
                return 0;
            }

            printf("[writer] Round %d/%d done.\n", round + 1, ROUNDS);

            if (sh->reader_done) 
            {
                printf("[writer] Reader stopped => exiting.\n");
                break;
            }
        }

        sh->writer_done = 1;
        kill(child, SIGUSR1);

        waitpid(child, NULL, 0);
        munmap(sh, sizeof(Shared));
        printf("[writer] Died.\n");
        return 0;
    }

    pid_t writer = getppid();
    printf("[reader] reader pid=%d, writer pid=%d\n", getpid(), writer);

    unsigned int expected = 0;
    int first = 1;
    size_t errors = 0;

    while (1) 
    {
        if (wait_for(&got_usr1) < 0)
        {
            printf("[reader] Get SIGINT => exiting.\n");
            sh->reader_done = 1;
            kill(writer, SIGUSR2);

            munmap(sh, sizeof(Shared));
            return 0;
        }

        if (sh->writer_done) 
        {
            printf("[reader] Writer stopped => exiting.\n");
            break;
        }

        if (first) 
        { 
            expected = sh->buf[0]; 
            first = 0; 
        }

        for (size_t i = 0; i < COUNT; i++) 
        {
            if (sh->buf[i] != expected) 
            {
                printf("Error! waited: %u, getted: %u (index: %zu)\n", expected, sh->buf[i], i);
                errors++;
                expected = sh->buf[i];
            }
            expected++;
        }

        kill(writer, SIGUSR2);
    }

    printf("Errors count: %zu\n", errors);
    munmap(sh, sizeof(Shared));
    return 0;
}