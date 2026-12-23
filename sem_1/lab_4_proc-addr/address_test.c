#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#define STACK_ALLOC (256 * 1024)

static volatile int anti_opti;
void recurse(int depth)
{
    char buf[STACK_ALLOC];
    memset(buf, depth & 0xFF, STACK_ALLOC);
    anti_opti = buf[0];
    
    sleep(0.5);
    if (depth < 30)
    {
        recurse(depth + 1);
    }

    return;
}

int main(void)
{
    printf("PID: %d\n", getpid());
    fflush(stdout);

    printf("\n Wait to start checking:\n");
    sleep(15);

    // ------------------------------------------------------------------------------ //
    printf("\n Stack test:\n");
    sleep(5);
    recurse(0);

    // ------------------------------------------------------------------------------ //
    printf("\n Heap set test:\n");
    sleep(5);

    #define HEAP_ITERS  10
    #define HEAP_CHUNK  (4 * 1024 * 1024)
    void *ptrs[HEAP_ITERS];

    for (int i = 0; i < HEAP_ITERS; i++) 
    {
        ptrs[i] = malloc(HEAP_CHUNK);
        memset(ptrs[i], i, HEAP_CHUNK);
        sleep(1);
    }

    // ------------------------------------------------------------------------------ //
    printf("\n Heap free test:\n");
    sleep(5);
    for (int i = 0; i < HEAP_ITERS; i++)
    {
        free(ptrs[i]);
        sleep(1);
    }

    // ------------------------------------------------------------------------------ //
    printf("\n ANONIMOUS mmap test:\n");
    sleep(5);
    size_t page = (size_t)getpagesize();
    size_t mmap_size = 10 * page;

    char *mregion = mmap(NULL, mmap_size,
                         PROT_READ | PROT_WRITE,
                         MAP_PRIVATE | MAP_ANONYMOUS,
                         -1, 0);
    if (mregion == MAP_FAILED)
    { 
        perror("mmap"); 
        return 1; 
    }
    memset(mregion, 0xAB, mmap_size);

    // ------------------------------------------------------------------------------ //
    printf("\n Region protect READ test:\n");
    sleep(5);

    mprotect(mregion, mmap_size, PROT_NONE);
    mprotect(mregion, mmap_size, PROT_WRITE);
    //char c = mregion[0];

    // ------------------------------------------------------------------------------ //
    printf("\n Region protect WRITE test:\n");
    sleep(5);

    mprotect(mregion, mmap_size, PROT_NONE);
    mprotect(mregion, mmap_size, PROT_READ);
    //mregion[0] = c;

    // ------------------------------------------------------------------------------ //
    printf("\n Pages 4-6 munmap test:\n");
    sleep(5);

    char *unmap_start = mregion + 3 * page;
    size_t unmap_size = 3 * page;

    mprotect(mregion, mmap_size, PROT_READ | PROT_WRITE);
    munmap(unmap_start, unmap_size);

    // ------------------------------------------------------------------------------ //
    printf("\n The end! Cleaning up:\n");

    munmap(mregion,                  3 * page);
    munmap(mregion + 6 * page,       4 * page);

    return 0;
}