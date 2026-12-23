#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int global_init = 42;
int global_uninit;
const int global_const = 100;

const char *global_const_str = "global string literal";

void print_addresses(void) 
{
    int local = 1;
    static int static_local = 2;
    const int local_const = 3;
    const char *local_str = "local string literal";

    printf("local:                  %p\n", (void*)&local);
    printf("static_local:           %p\n", (void*)&static_local);
    printf("local_const:            %p\n", (void*)&local_const);
    printf("local_str (address of pointer):     %p\n", (void*)&local_str);
    printf("local_str (address of string):      %p\n", (void*)local_str);
    printf("global_init:            %p\n", (void*)&global_init);
    printf("global_uninit:          %p\n", (void*)&global_uninit);
    printf("global_const:           %p\n", (void*)&global_const);
    printf("global_const_str:       %p\n", (void*)global_const_str);
}

char *return_local_address(void) 
{
    char buffer[20] = "This is stack???";
    return buffer;
}

void heap_print(void) 
{
    char *buf1 = malloc(100);
    strcpy(buf1, "hello world");
    printf("buf1: %p, content: %s\n", (void*)buf1, buf1);
    free(buf1);

    printf("After free(buf1): %s\n", buf1);

    char *buf2 = malloc(100);
    strcpy(buf2, "second buffer");
    printf("buf2: %p, content: %s\n", (void*)buf2, buf2);

    char *mid = buf2 + 50;
    printf("Bad pointer to buf2: %p\n", (void*)mid);
    //free(mid);
    printf("buf2 after bad free(mid): %s\n", buf2);
}

void env_var_print(void) 
{
    const char *name = "ENV_VAR";

    char *val = getenv(name);
    printf("ENV_VAR before setenv: %s\n", val);

    setenv(name, "new_value", 1);

    val = getenv(name);
    printf("ENV_VAR after setenv: %s\n", val);
}

int main(void) 
{
    printf("PID: %d\n", getpid());
    puts("");
    sleep(15);

    print_addresses();
    puts("");

    char *p = return_local_address();
    printf("local_returned (pointer): %p\n", (void*)p);
    printf("local_returned (content): %s\n", p);
    puts("");

    heap_print();
    puts("");

    env_var_print();
    puts("");

    getchar();

    return 0;
}