/*
 * command.h
 *
 * Shared data structures for minishell.
 *
 * The parser (shell.y) does not execute anything. It only builds these
 * structures. After parsing finishes, main.c passes the finished
 * structure to the executor (executor.c).
 */

#ifndef COMMAND_H
#define COMMAND_H

#include <stddef.h>

/* The assignment only requires a single pipeline: cmd1 | cmd2 */
#define MAX_PIPELINE_COMMANDS 2

/*
 * One simple command, for example:  sort -r < input.txt >> output.txt
 *
 * arguments      -> {"sort", "-r", NULL}  (NULL-terminated, like argv)
 * input_file     -> "input.txt"   (NULL if there is no < redirection)
 * output_file    -> "output.txt"  (NULL if there is no > or >> redirection)
 * append_output  -> 1 for >>, 0 for >
 *
 * The words are stored exactly as typed. $VAR expansion happens later,
 * in the executor, just before the command runs.
 */
struct simple_command {
    char **arguments;
    int argument_count;
    int capacity;
    char *input_file;
    char *output_file;
    int append_output;
};

/*
 * One full command line (everything typed before pressing Enter).
 *
 * A command line is either:
 *   1. A pipeline of one or two simple commands, possibly ending with &
 *   2. A variable assignment such as NAME=value
 */
struct command_line {
    struct simple_command *commands[MAX_PIPELINE_COMMANDS];
    int command_count;
    int background;       /* 1 if the line ended with & */
    char *assign_name;    /* not NULL only for NAME=value lines */
    char *assign_value;
};

/* Memory helpers: print an error and exit if memory runs out */
void *checked_malloc(size_t size);
char *checked_strdup(const char *text);

/* Functions used by the parser to build the structures */
struct simple_command *create_simple_command(char *command_name);
void add_argument(struct simple_command *command, char *argument);
void set_input_file(struct simple_command *command, char *file_name);
void set_output_file(struct simple_command *command, char *file_name,
                     int append);
struct command_line *create_pipeline(struct simple_command *first,
                                     struct simple_command *second);
struct command_line *create_assignment(char *name, char *value);

/* Functions used to release the structures */
void free_simple_command(struct simple_command *command);
void free_command_line(struct command_line *line);

#endif
