/*
 * main.c
 *
 * Entry point of minishell.
 *
 * The main loop:
 *   1. collect finished background processes
 *   2. print the prompt "minishell> "
 *   3. call yyparse() to read and parse ONE command line
 *      (Flex splits it into tokens, Bison builds a struct command_line)
 *   4. give the structure to the executor
 *   5. free the structure
 *   6. stop on exit or Ctrl-D, otherwise go back to step 1
 */

#include <stdio.h>
#include <unistd.h>
#include "builtins.h"
#include "command.h"
#include "executor.h"

/* Defined in the Bison and Flex generated code */
int yyparse(void);
int yylex_destroy(void);
extern struct command_line *parsed_line;
extern int reached_eof;

int main(void)
{
    /* Only show the prompt when a person is typing at a terminal.
       When input comes from a file or a pipe (automated tests),
       the output stays clean. */
    int interactive = isatty(STDIN_FILENO);

    while (1) {
        reap_background_processes();

        if (interactive) {
            printf("minishell> ");
            fflush(stdout);
        }

        parsed_line = NULL;
        yyparse();

        /* parsed_line is NULL for empty lines and syntax errors */
        if (parsed_line != NULL) {
            execute_command_line(parsed_line);
            free_command_line(parsed_line);
            parsed_line = NULL;
        }

        if (exit_requested)
            break;

        if (reached_eof) {
            if (interactive)
                printf("exit\n");   /* move to a new line after Ctrl-D */
            break;
        }
    }

    /* Release the scanner's internal buffers before leaving */
    yylex_destroy();
    return last_exit_status;
}
