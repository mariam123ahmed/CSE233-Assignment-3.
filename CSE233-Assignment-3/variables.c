/*
 * variables.c
 *
 * Environment variable support for minishell.
 *
 * The shell inherits its environment from the process that started it
 * (for example bash). getenv() reads that environment, and setenv()
 * changes it. Child processes created with fork() get a copy of the
 * environment automatically, and execvp() passes it to the new program.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "command.h"
#include "executor.h"
#include "variables.h"

/* A simple growing string used while building the expanded word */
struct string_buffer {
    char *text;
    size_t length;
    size_t capacity;
};

static void buffer_append(struct string_buffer *buffer, const char *text,
                          size_t text_length)
{
    while (buffer->length + text_length + 1 > buffer->capacity) {
        char *bigger;

        buffer->capacity *= 2;
        bigger = realloc(buffer->text, buffer->capacity);
        if (bigger == NULL) {
            perror("minishell: realloc");
            exit(1);
        }
        buffer->text = bigger;
    }
    memcpy(buffer->text + buffer->length, text, text_length);
    buffer->length += text_length;
    buffer->text[buffer->length] = '\0';
}

/* A variable name starts with a letter or '_' and continues with
   letters, digits or '_' */
static int is_name_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static int is_name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

char *expand_variables(const char *word)
{
    struct string_buffer result;
    const char *position = word;

    result.capacity = strlen(word) + 16;
    result.length = 0;
    result.text = checked_malloc(result.capacity);
    result.text[0] = '\0';

    while (*position != '\0') {
        if (position[0] == '$' && is_name_start(position[1])) {
            /* $NAME: find the end of the name and look it up */
            const char *name_start = position + 1;
            const char *name_end = name_start;
            char *name;
            char *value;

            while (is_name_char(*name_end))
                name_end++;

            name = checked_malloc(name_end - name_start + 1);
            memcpy(name, name_start, name_end - name_start);
            name[name_end - name_start] = '\0';

            value = getenv(name);
            if (value != NULL)          /* undefined -> empty string */
                buffer_append(&result, value, strlen(value));

            free(name);
            position = name_end;
        } else if (position[0] == '$' && position[1] == '?') {
            /* $? : exit status of the last command */
            char status_text[16];

            snprintf(status_text, sizeof(status_text), "%d", last_exit_status);
            buffer_append(&result, status_text, strlen(status_text));
            position += 2;
        } else {
            /* Normal character (a lone '$' is also kept as it is) */
            buffer_append(&result, position, 1);
            position++;
        }
    }

    return result.text;
}

int assign_variable(const char *name, const char *raw_value)
{
    char *value;

    /* The scanner only returns NAME= for a valid name (a letter or _
       followed by letters, digits or _), so the name needs no check here.
       The value itself may use other variables, e.g. DIR=$HOME */
    value = expand_variables(raw_value);
    if (setenv(name, value, 1) != 0) {
        perror("minishell: setenv");
        free(value);
        return 1;
    }
    free(value);
    return 0;
}
