#include <stdio.h>
#include <unistd.h>

int main() 
{
    printf("RUID (real): %d\n", getuid());
    printf("EUID (effective): %d\n", geteuid());

    FILE *f = fopen("secret.txt", "r");
    if (!f) 
    { 
        perror("Error!"); 
        return 1; 
    }

    char buf[256];
    while (fgets(buf, sizeof(buf), f)) 
    {
        printf("%s", buf);
    }

    fclose(f);
    return 0;
}