#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libgen.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>

#define BUFFER_SIZE 4096

int do_create_dir(int argc, char **argv);
int do_list_dir(int argc, char **argv);
int do_remove_dir(int argc, char **argv);
int do_create_file(int argc, char **argv);
int do_cat_file(int argc, char **argv);
int do_remove_file(int argc, char **argv);
int do_create_symlink(int argc, char **argv);
int do_read_link(int argc, char **argv);
int do_cat_symlink(int argc, char **argv);
int do_remove_symlink(int argc, char **argv);
int do_create_hardlink(int argc, char **argv);
int do_remove_hardlink(int argc, char **argv);
int do_stat_file(int argc, char **argv);
int do_chmod_file(int argc, char **argv);

typedef struct st_command {
    const char *name;
    int (*func)(int argc, char **argv);
    const char *how_to_use;
} command;

static const command commands[] = {
    {"create_dir",      do_create_dir,      "create_dir <dirname>"},
    {"list_dir",        do_list_dir,        "list_dir <dirname>"},
    {"remove_dir",      do_remove_dir,      "remove_dir <dirname>"},
    {"create_file",     do_create_file,     "create_file <filename>"},
    {"cat_file",        do_cat_file,        "cat_file <filename>"},
    {"remove_file",     do_remove_file,     "remove_file <filename>"},
    {"create_symlink",  do_create_symlink,  "create_symlink <target> <linkpath>"},
    {"read_link",       do_read_link,       "read_link <linkpath>"},
    {"cat_symlink",     do_cat_symlink,     "cat_symlink <linkpath>"},
    {"remove_symlink",  do_remove_symlink,  "remove_symlink <linkpath>"},
    {"create_hardlink", do_create_hardlink, "create_hardlink <target> <linkpath>"},
    {"remove_hardlink", do_remove_hardlink, "remove_hardlink <linkpath>"},
    {"stat_file",       do_stat_file,       "stat_file <filename>"},
    {"chmod_file",      do_chmod_file,      "chmod_file <filename> <mode>"},
    {NULL, NULL, NULL}
};

void print_howtouse(const char *progname) 
{
    fprintf(stderr, "How to use: %s <command> [arguments]\n", progname);
    fprintf(stderr, "Available commands:\n");
    for (const command *cmd = commands; cmd->name; cmd++) 
    {
        fprintf(stderr, "  %s\n", cmd->how_to_use);
    }
}

int main(int argc, char **argv) 
{
    char *prog_name = basename(argv[0]);

    for (const command *cmd = commands; cmd->name; cmd++) 
    {
        if (strcmp(prog_name, cmd->name) == 0) 
        {
            return cmd->func(argc - 1, argv + 1);
        }
    }

    fprintf(stderr, "Unknown command: %s\n", prog_name);
    print_howtouse(prog_name);
    return EXIT_FAILURE;
}

// 1. Create directory
int do_create_dir(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: create_dir <dirname>\n");
        return EXIT_FAILURE;
    }

    if (syscall(SYS_mkdir, argv[0], 0755) == -1) 
    {
        perror("SYS_mkdir");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// 2. Print directory content
int do_list_dir(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: list_dir <dirname>\n");
        return EXIT_FAILURE;
    }

    DIR *dir = opendir(argv[0]);
    if (!dir) 
    {
        perror("opendir");
        return EXIT_FAILURE;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) 
    {
        printf("%s\n", entry->d_name);
    }
    closedir(dir);
    return EXIT_SUCCESS;
}

// 3. Delete directory
int do_remove_dir(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: remove_dir <dirname>\n");
        return EXIT_FAILURE;
    }

    if (unlinkat(AT_FDCWD, argv[0], AT_REMOVEDIR) == -1) 
    {
        perror("rmdir");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// 4. Create file
int do_create_file(int argc, char **argv) 
{
    if (argc != 1) {
        fprintf(stderr, "How to use: create_file <filename>\n");
        return EXIT_FAILURE;
    }

    int fd = open(argv[0], O_WRONLY|O_CREAT|O_CLOEXEC, 0644);
	if (fd < 0)
    {
        perror("[do_create_file]: open");
		return EXIT_FAILURE;
    }
	close(fd);
    return EXIT_SUCCESS;
}

// 5. Print file content
int do_cat_file(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: cat_file <filename>\n");
        return EXIT_FAILURE;
    }

    int fd = open(argv[0], O_RDONLY);
    if (fd == -1) {
        perror("[do_cat_file] open");
        return EXIT_FAILURE;
    }

    char buf[BUFFER_SIZE];
    ssize_t n;
    while ((n = read(fd, buf, sizeof(buf))) > 0) 
    {
        if (write(STDOUT_FILENO, buf, n) == -1) 
        {
            perror("write");
            close(fd);
            return EXIT_FAILURE;
        }
    }
    if (n == -1) 
    {
        perror("read");
        close(fd);
        return EXIT_FAILURE;
    }
    close(fd);
    return EXIT_SUCCESS;
}

// 6. Delete file
int do_remove_file(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: remove_file <filename>\n");
        return EXIT_FAILURE;
    }

    if (unlink(argv[0]) == -1) 
    {
        perror("unlink");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// 7. Create symlink
int do_create_symlink(int argc, char **argv) 
{
    if (argc != 2) 
    {
        fprintf(stderr, "How to use: create_symlink <target> <linkpath>\n");
        return EXIT_FAILURE;
    }

    if (symlink(argv[0], argv[1]) == -1) 
    {
        perror("symlink");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// 8. Print symlink link
int do_read_link(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: readlink <linkpath>\n");
        return EXIT_FAILURE;
    }

    char buf[PATH_MAX];
    ssize_t len = readlink(argv[0], buf, sizeof(buf) - 1);
    if (len == -1) 
    {
        perror("readlink");
        return EXIT_FAILURE;
    }
    buf[len] = '\0';
    printf("%s\n", buf);
    return EXIT_SUCCESS;
}

// 9. Print symlink content
int do_cat_symlink(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: cat_symlink <linkpath>\n");
        return EXIT_FAILURE;
    }

    return do_cat_file(1, argv);
}

// 10. Delete symlink 
int do_remove_symlink(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: remove_symlink <linkpath>\n");
        return EXIT_FAILURE;
    }

    if (unlink(argv[0]) == -1) 
    {
        perror("unlink");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// 11. Create hardlink 
int do_create_hardlink(int argc, char **argv) 
{
    if (argc != 2) 
    {
        fprintf(stderr, "How to use: create_hardlink <target> <linkpath>\n");
        return EXIT_FAILURE;
    }

    if (link(argv[0], argv[1]) == -1) 
    {
        perror("link");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// 12. Delete hardlink 
int do_remove_hardlink(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: remove_hardlink <linkpath>\n");
        return EXIT_FAILURE;
    }

    if (unlink(argv[0]) == -1) 
    {
        perror("unlink");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

const char* file_type_string(mode_t mode) 
{
    if (S_ISREG(mode))  return "regular file";
    if (S_ISDIR(mode))  return "directory";
    if (S_ISFIFO(mode)) return "pipe";
    if (S_ISLNK(mode))  return "symbolic link";
    if (S_ISSOCK(mode)) return "socket";
    return "undefined type";
}
void print_permissions(mode_t mode) 
{
    char perm[11];
    perm[0] = (S_ISDIR(mode)) ? 'd' : '-';
    perm[1] = (mode & S_IRUSR) ? 'r' : '-';
    perm[2] = (mode & S_IWUSR) ? 'w' : '-';
    perm[3] = (mode & S_IXUSR) ? 'x' : '-';
    perm[4] = (mode & S_IRGRP) ? 'r' : '-';
    perm[5] = (mode & S_IWGRP) ? 'w' : '-';
    perm[6] = (mode & S_IXGRP) ? 'x' : '-';
    perm[7] = (mode & S_IROTH) ? 'r' : '-';
    perm[8] = (mode & S_IWOTH) ? 'w' : '-';
    perm[9] = (mode & S_IXOTH) ? 'x' : '-';
    perm[10] = '\0';

    printf("Permissions: %s\n", perm);
}
// 13. Print chmod and links count 
int do_stat_file(int argc, char **argv) 
{
    if (argc != 1) 
    {
        fprintf(stderr, "How to use: stat_file <filename>\n");
        return EXIT_FAILURE;
    }

    struct stat st;
    if (lstat(argv[0], &st) == -1) 
    {
        perror("stat");
        return EXIT_FAILURE;
    }

    printf("File name: %s\n", argv[0]);

    printf("File type: %s\n", file_type_string(st.st_mode));

    print_permissions(st.st_mode);

    printf("Hard links count: %lu\n", (unsigned long)st.st_nlink);

    struct passwd *pwd = getpwuid(st.st_uid);
    if (pwd == NULL) 
    {
        printf("Owner (UID): %d\n", st.st_uid);
    } 
    else 
    {
        printf("Owner name: %s\n", pwd->pw_name);
    }

    struct group *grp = getgrgid(st.st_gid);
    if (grp == NULL) 
    {
        printf("Group (GID): %d\n", st.st_gid);
    } 
    else 
    {
        printf("Group name: %s\n", grp->gr_name);
    }

    printf("Inode: %lu\n", (unsigned long)st.st_ino);

    printf("Size: %ld bytes\n", (long)st.st_size);

    char time_buf[64];
    strftime(time_buf, sizeof(time_buf), "%c", localtime(&st.st_mtime));
    printf("Last edit: %s\n", time_buf);
    strftime(time_buf, sizeof(time_buf), "%c", localtime(&st.st_ctime));
    printf("Last modified: %s\n", time_buf);

    printf("Count of blocks: %ld\n", (long)st.st_blocks);
    printf("Size on drive: %ld bytes\n", (long)st.st_blocks * 512);

    return EXIT_SUCCESS;
}

// 14. Edit chmod
int do_chmod_file(int argc, char **argv) 
{
    if (argc != 2) 
    {
        fprintf(stderr, "How to use: chmod_file <filename> <mode>\n");
        return EXIT_FAILURE;
    }

    char *endptr;
    long mode = strtol(argv[1], &endptr, 8);
    if (*endptr != '\0' || mode < 0 || mode > 07777) 
    {
        fprintf(stderr, "Invalid mode: %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    if (fchmodat(AT_FDCWD, argv[0], (mode_t)mode, AT_SYMLINK_NOFOLLOW) == -1)
    {
        perror("chmod");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}