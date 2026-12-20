/*
 * command.c
 *
 * Creates and frees the command structures defined in command.h.
 * These functions are called from the parser actions in shell.y.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command.h"

/* malloc() that never returns NULL: the shell stops if memory runs out */
void *checked_malloc(size_t size)
{
    void *memory = malloc(size);

    if (memory == NULL) {
        perror("minishell: malloc");
        exit(1);
    }
    return memory;
}

/* strdup() that never returns NULL */
char *checked_strdup(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = checked_malloc(length);

    memcpy(copy, text, length);
    return copy;
}

/* Creates a simple command whose first word is the command name */
struct simple_command *create_simple_command(char *command_name)
{
    struct simple_command *command = checked_malloc(sizeof(*command));

    command->capacity = 4;
    command->argument_count = 0;
    command->arguments = checked_malloc(command->capacity * sizeof(char *));
    command->arguments[0] = NULL;
    command->input_file = NULL;
    command->output_file = NULL;
    command->append_output = 0;

    add_argument(command, command_name);
    return command;
}

/*
 * Adds one word to the end of the argument list.
 * The list grows when it is full and always stays NULL-terminated,
 * so it can be passed directly to execvp() later.
 */
void add_argument(struct simple_command *command, char *argument)
{
    /* +1 keeps room for the NULL at the end */
    if (command->argument_count + 1 >= command->capacity) {
        int new_capacity = command->capacity * 2;
        char **new_list = realloc(command->arguments,
                                  new_capacity * sizeof(char *));

        if (new_list == NULL) {
            perror("minishell: realloc");
            exit(1);
        }
        command->arguments = new_list;
        command->capacity = new_capacity;
    }

    command->arguments[command->argument_count] = argument;
    command->argument_count++;
    command->arguments[command->argument_count] = NULL;
}

/* Stores the file name of "< file". If given twice, the last one is used. */
void set_input_file(struct simple_command *command, char *file_name)
{
    free(command->input_file);
    command->input_file = file_name;
}

/* Stores the file name of "> file" (append = 0) or ">> file" (append = 1) */
void set_output_file(struct simple_command *command, char *file_name,
                     int append)
{
    free(command->output_file);
    command->output_file = file_name;
    command->append_output = append;
}

/* Creates a command line from one command, or from cmd1 | cmd2 */
struct command_line *create_pipeline(struct simple_command *first,
                                     struct simple_command *second)
{
    struct command_line *line = checked_malloc(sizeof(*line));

    line->commands[0] = first;
    line->commands[1] = second;
    line->command_count = (second == NULL) ? 1 : 2;
    line->background = 0;
    line->assign_name = NULL;
    line->assign_value = NULL;
    return line;
}

/* Creates a command line that represents NAME=value */
struct command_line *create_assignment(char *name, char *value)
{
    struct command_line *line = create_pipeline(NULL, NULL);

    line->command_count = 0;
    line->assign_name = name;
    line->assign_value = value;
    return line;
}

void free_simple_command(struct simple_command *command)
{
    int i;

    if (command == NULL)
        return;

    for (i = 0; i < command->argument_count; i++)
        free(command->arguments[i]);
    free(command->arguments);
    free(command->input_file);
    free(command->output_file);
    free(command);
}

void free_command_line(struct command_line *line)
{
    int i;

    if (line == NULL)
        return;

    for (i = 0; i < MAX_PIPELINE_COMMANDS; i++)
        free_simple_command(line->commands[i]);
    free(line->assign_name);
    free(line->assign_value);
    free(line);
}
