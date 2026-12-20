/*
 * executor.c
 *
 * Runs the command structures built by the parser.
 *
 * - A single external command:  fork() -> child: redirections + execvp()
 *                                parent: waitpid()
 * - A built-in command (cd, pwd, exit) runs inside the shell process.
 * - A pipeline cmd1 | cmd2:      pipe() + two fork()s, dup2() connects
 *                                cmd1's stdout to cmd2's stdin,
 *                                the parent waits for both children.
 * - NAME=value:                  setenv() in the shell process.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "builtins.h"
#include "command.h"
#include "executor.h"
#include "variables.h"

int last_exit_status = 0;

/*
 * Builds the final argv for execvp(): every word is passed through
 * $VAR expansion. Words that become empty (for example an undefined
 * variable) are removed, like in bash. The result is NULL-terminated
 * and must be released with free_argument_list().
 */
static char **expand_arguments(struct simple_command *command)
{
    char **arguments;
    int count = 0;
    int i;

    arguments = checked_malloc((command->argument_count + 1) * sizeof(char *));

    for (i = 0; i < command->argument_count; i++) {
        char *expanded = expand_variables(command->arguments[i]);

        if (expanded[0] == '\0') {
            free(expanded);
        } else {
            arguments[count] = expanded;
            count++;
        }
    }
    arguments[count] = NULL;
    return arguments;
}

static void free_argument_list(char **arguments)
{
    int i;

    for (i = 0; arguments[i] != NULL; i++)
        free(arguments[i]);
    free(arguments);
}

/*
 * Opens file_name with the given flags and makes target_fd (0 for stdin,
 * 1 for stdout) refer to it with dup2(). The extra descriptor returned by
 * open() is closed afterwards so it does not leak.
 * Returns 0 on success, -1 on error.
 */
static int redirect_to_file(const char *raw_name, int flags, int target_fd)
{
    char *file_name = expand_variables(raw_name);
    int file_fd;

    if (file_name[0] == '\0') {
        fprintf(stderr, "minishell: %s: ambiguous redirect\n", raw_name);
        free(file_name);
        return -1;
    }

    file_fd = open(file_name, flags, 0644);
    if (file_fd == -1) {
        fprintf(stderr, "minishell: %s: %s\n", file_name, strerror(errno));
        free(file_name);
        return -1;
    }

    if (dup2(file_fd, target_fd) == -1) {
        perror("minishell: dup2");
        close(file_fd);
        free(file_name);
        return -1;
    }

    close(file_fd);
    free(file_name);
    return 0;
}

/* Applies the <, > and >> redirections of one command */
static int apply_redirections(struct simple_command *command)
{
    if (command->input_file != NULL) {
        if (redirect_to_file(command->input_file, O_RDONLY,
                             STDIN_FILENO) == -1)
            return -1;
    }

    if (command->output_file != NULL) {
        int flags = O_WRONLY | O_CREAT;

        /* > empties the file first, >> writes at the end of it */
        flags |= command->append_output ? O_APPEND : O_TRUNC;
        if (redirect_to_file(command->output_file, flags,
                             STDOUT_FILENO) == -1)
            return -1;
    }
    return 0;
}

/*
 * Code that runs in a child process after fork(). It never returns:
 * either execvp() replaces the child with the new program, or the child
 * ends with _exit().
 */
static void run_child_command(struct simple_command *command,
                              char **arguments)
{
    int error_number;

    if (apply_redirections(command) == -1)
        _exit(1);

    /* Nothing left to run (e.g. the only word was an empty variable) */
    if (arguments[0] == NULL)
        _exit(0);

    /* A built-in inside a pipeline (e.g. pwd | cat) runs in the child */
    if (is_builtin(arguments[0])) {
        int status = run_builtin(arguments);

        fflush(stdout);
        _exit(status);
    }

    /* execvp() searches the PATH when the name has no '/' in it.
       It only returns if something went wrong. */
    execvp(arguments[0], arguments);

    error_number = errno;
    if (error_number == ENOENT && strchr(arguments[0], '/') == NULL)
        fprintf(stderr, "minishell: %s: command not found\n", arguments[0]);
    else
        fprintf(stderr, "minishell: %s: %s\n", arguments[0],
                strerror(error_number));

    /* 127 = not found, 126 = found but could not be executed (bash style) */
    _exit(error_number == ENOENT ? 127 : 126);
}

/* Waits for one child and converts its status to a shell exit code */
static int wait_for_child(pid_t pid)
{
    int status;

    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR) {
            perror("minishell: waitpid");
            return 1;
        }
    }

    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return 1;
}

/*
 * Runs a built-in in the shell process. If it has redirections
 * (e.g. pwd > file), stdin/stdout are saved with dup(), redirected,
 * and restored afterwards so the shell keeps its own terminal.
 */
static int run_builtin_in_shell(struct simple_command *command,
                                char **arguments)
{
    int saved_input = dup(STDIN_FILENO);
    int saved_output = dup(STDOUT_FILENO);
    int status;

    if (saved_input == -1 || saved_output == -1) {
        perror("minishell: dup");
        if (saved_input != -1)
            close(saved_input);
        if (saved_output != -1)
            close(saved_output);
        return 1;
    }

    if (apply_redirections(command) == -1)
        status = 1;
    else
        status = run_builtin(arguments);

    fflush(stdout);
    dup2(saved_input, STDIN_FILENO);
    dup2(saved_output, STDOUT_FILENO);
    close(saved_input);
    close(saved_output);
    return status;
}

/* Runs one simple command (no pipe) */
static void execute_single_command(struct command_line *line)
{
    struct simple_command *command = line->commands[0];
    char **arguments = expand_arguments(command);
    pid_t pid;

    if (arguments[0] != NULL && is_builtin(arguments[0])) {
        last_exit_status = run_builtin_in_shell(command, arguments);
        free_argument_list(arguments);
        return;
    }

    /* Flush our own output so the child does not inherit a full buffer */
    fflush(stdout);

    pid = fork();
    if (pid == -1) {
        perror("minishell: fork");
        last_exit_status = 1;
    } else if (pid == 0) {
        run_child_command(command, arguments);
    } else if (line->background) {
        printf("[%d]\n", (int)pid);
        last_exit_status = 0;
    } else {
        last_exit_status = wait_for_child(pid);
    }

    free_argument_list(arguments);
}

/* Runs cmd1 | cmd2 */
static void execute_pipeline(struct command_line *line)
{
    char **first_arguments = expand_arguments(line->commands[0]);
    char **second_arguments = expand_arguments(line->commands[1]);
    int pipe_fds[2];    /* pipe_fds[0] = read end, pipe_fds[1] = write end */
    pid_t first_pid;
    pid_t second_pid;

    if (pipe(pipe_fds) == -1) {
        perror("minishell: pipe");
        last_exit_status = 1;
        goto cleanup;
    }

    fflush(stdout);

    /* First child: its standard output goes into the pipe */
    first_pid = fork();
    if (first_pid == -1) {
        perror("minishell: fork");
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        last_exit_status = 1;
        goto cleanup;
    }
    if (first_pid == 0) {
        dup2(pipe_fds[1], STDOUT_FILENO);
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        run_child_command(line->commands[0], first_arguments);
    }

    /* Second child: its standard input comes from the pipe */
    second_pid = fork();
    if (second_pid == -1) {
        perror("minishell: fork");
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        wait_for_child(first_pid);
        last_exit_status = 1;
        goto cleanup;
    }
    if (second_pid == 0) {
        dup2(pipe_fds[0], STDIN_FILENO);
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        run_child_command(line->commands[1], second_arguments);
    }

    /* The parent must close both ends. If the write end stayed open,
       cmd2 would never see end-of-file and the shell would hang. */
    close(pipe_fds[0]);
    close(pipe_fds[1]);

    if (line->background) {
        printf("[%d] [%d]\n", (int)first_pid, (int)second_pid);
        last_exit_status = 0;
    } else {
        /* Wait for both children; the pipeline's status is cmd2's */
        wait_for_child(first_pid);
        last_exit_status = wait_for_child(second_pid);
    }

cleanup:
    free_argument_list(first_arguments);
    free_argument_list(second_arguments);
}

void execute_command_line(struct command_line *line)
{
    if (line->assign_name != NULL)
        last_exit_status = assign_variable(line->assign_name,
                                           line->assign_value);
    else if (line->command_count == 1)
        execute_single_command(line);
    else if (line->command_count == 2)
        execute_pipeline(line);
}

void reap_background_processes(void)
{
    int status;
    pid_t pid;

    /* WNOHANG: do not block, only collect children that already ended */
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0)
        printf("[%d] done\n", (int)pid);
    fflush(stdout);
}
