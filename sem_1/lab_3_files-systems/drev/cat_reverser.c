#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <limits.h>

#define BUF_SIZE 256

int reverse_file_content(const char *src_path, const char *dst_path) 
{
    FILE *src = fopen(src_path, "rb");
    if (!src) 
    {
        fprintf(stderr, "[Error] Can't open source file: %s!\n", src_path);
        return EXIT_FAILURE;
    }
    FILE *dst = fopen(dst_path, "wb");
    if (!dst) 
    {
        fprintf(stderr, "[Error] Can't open dest file: %s!\n", dst_path);
        return EXIT_FAILURE;
    }

    do
    {
        unsigned char buffer[BUF_SIZE];
        size_t bytes_read = fread(buffer, 1, BUF_SIZE, src);

        if (bytes_read < BUF_SIZE) 
        {
            if (ferror(src))
            {
                fprintf(stderr, "[Error] Can't read source file: %s!\n", src_path);
                fclose(src);
                fclose(dst);
                return EXIT_FAILURE;
            }
        }

        for (long i = bytes_read - 1; i >= 0; i--)
        {
            if (fputc(buffer[i], dst) == EOF)
            {
                fprintf(stderr, "[Error] Can't write in dest file: %s!\n", dst_path);
                fclose(src);
                fclose(dst);
                return EXIT_FAILURE;
            }
        }
    } while(!feof(src));

    fclose(src);
    fclose(dst);
    return 0;
}

void reverse_string(char *str) {
    if (str == NULL || strlen(str) <= 1)
    {
    	return;
    }
    
    size_t len = strlen(str);
    char temp;
    for (size_t i = 0; i < len / 2; i++) 
    {
        temp = str[i];
        str[i] = str[len - 1 - i];
        str[len - 1 - i] = temp;
    }
}

const char* get_filename(const char *path) 
{
    if (path == NULL || *(path) == '\0') 
    {
        return NULL;
    }
    
    char *file_name = strdup(strrchr(path, '/') + 1);
    
    return file_name;
}

int is_directory(const char *path) 
{
    struct stat statbuf;

    if (stat(path, &statbuf) != 0 || S_ISDIR(statbuf.st_mode) != 0)
    {
        return 0;
    }
    
    return EXIT_FAILURE;
}

int main(int argc, char *argv[])
{
	if (argc != 2) 
	{
        fprintf(stderr, "[Error] Incorrect arguments! How to use: %s <path_to_dir>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *src_dir = argv[1];

    if (is_directory(src_dir))
    {
        fprintf(stderr, "[Error] '%s' is not a directory\n", src_dir);
        return EXIT_FAILURE;
    }

    char *rev_dir_name = (char *) get_filename(src_dir);
    reverse_string(rev_dir_name);

    if (mkdir(rev_dir_name, 0755) != 0) 
    {
    	fprintf(stderr, "[Error] Can't create a new directory with name: %s!\n", rev_dir_name);
        free(rev_dir_name);
        return EXIT_FAILURE;
    }

    printf("Directory was created: %s\n", rev_dir_name);

    DIR *dir = opendir(src_dir);
    if (!dir) 
    {
        fprintf(stderr, "[Error] Can't open a source directory: %s!\n", src_dir);
        perror("Cant open source:");
        free(rev_dir_name);
        return EXIT_FAILURE;
    }

    struct dirent *entry;
    int files_processed = 0;
    while ((entry = readdir(dir)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) 
        {
            continue;
        }

        char src_path[PATH_MAX];
        snprintf(src_path, sizeof(src_path), "%s/%s", src_dir, entry->d_name);

        struct stat file_st;
        if (stat(src_path, &file_st) != 0 || !S_ISREG(file_st.st_mode)) 
        {
            continue;
        }

        char *rev_file_name = strdup(entry->d_name);
        if (!rev_file_name) 
        {
            fprintf(stderr, "[Error] Can't copy file name. Strdup error!\n");
            perror("Cant copy name:");
            continue;
        }
        reverse_string(rev_file_name);

        char dst_path[PATH_MAX];
        snprintf(dst_path, sizeof(dst_path), "%s/%s", rev_dir_name, rev_file_name);

        if (reverse_file_content(src_path, dst_path) == 0)
        {
            printf("File processed: %s -> %s\n", entry->d_name, rev_file_name);
            files_processed++;
        } 
        else 
        {
            fprintf(stderr, "[Error] Can't processed file: %s!\n", entry->d_name);
        }

        free(rev_file_name);
    }

    closedir(dir);
    free(rev_dir_name);

    printf("The end. Files processed: %d\n", files_processed);
    return 0;
}
