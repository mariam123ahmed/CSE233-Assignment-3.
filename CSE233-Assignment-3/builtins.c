/*
 * builtins.c
 *
 * Built-in commands of minishell: cd, pwd and exit.
 *
 * cd must be a built-in: if it ran in a child process, only the child's
 * directory would change and the shell would stay where it was.
 * exit must also run in the shell, because it has to stop the shell itself.
 */

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtins.h"
#include "executor.h"

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

int exit_requested = 0;

/* cd [dir]: change the current working directory */
static int builtin_cd(char **arguments)
{
    const char *directory = arguments[1];
    char new_directory[PATH_MAX];

    if (arguments[1] != NULL && arguments[2] != NULL) {
        fprintf(stderr, "minishell: cd: too many arguments\n");
        return 1;
    }

    /* Without an argument, go to the home directory (like bash) */
    if (directory == NULL) {
        directory = getenv("HOME");
        if (directory == NULL || directory[0] == '\0') {
            fprintf(stderr, "minishell: cd: no directory given "
                            "and HOME is not set\n");
            return 1;
        }
    }

    if (chdir(directory) != 0) {
        fprintf(stderr, "minishell: cd: %s: %s\n", directory, strerror(errno));
        return 1;
    }

    /* Keep $PWD up to date so that echo $PWD shows the new directory */
    if (getcwd(new_directory, sizeof(new_directory)) != NULL)
        setenv("PWD", new_directory, 1);

    return 0;
}

/* pwd: print the current working directory */
static int builtin_pwd(void)
{
    char current_directory[PATH_MAX];

    if (getcwd(current_directory, sizeof(current_directory)) == NULL) {
        perror("minishell: pwd");
        return 1;
    }
    printf("%s\n", current_directory);
    fflush(stdout);
    return 0;
}

/* exit [status]: ask main.c to stop the shell */
static int builtin_exit(char **arguments)
{
    int status = last_exit_status;

    if (arguments[1] != NULL) {
        char *end;
        long value = strtol(arguments[1], &end, 10);

        if (*end != '\0' || end == arguments[1]) {
            fprintf(stderr, "minishell: exit: %s: numeric argument required\n",
                    arguments[1]);
            exit_requested = 1;
            return 2;
        }
        if (arguments[2] != NULL) {
            fprintf(stderr, "minishell: exit: too many arguments\n");
            return 1;   /* do not exit, like bash */
        }
        status = (int)(value & 0xFF);
    }

    /* main.c frees all memory and leaves the loop */
    exit_requested = 1;
    return status;
}

int is_builtin(const char *name)
{
    return strcmp(name, "cd") == 0 ||
           strcmp(name, "pwd") == 0 ||
           strcmp(name, "exit") == 0;
}

int run_builtin(char **arguments)
{
    if (strcmp(arguments[0], "cd") == 0)
        return builtin_cd(arguments);
    if (strcmp(arguments[0], "pwd") == 0)
        return builtin_pwd();
    if (strcmp(arguments[0], "exit") == 0)
        return builtin_exit(arguments);
    return 1;
}
