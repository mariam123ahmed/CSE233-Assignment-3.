/*
 * variables.h
 *
 * Environment variable support: $VAR expansion and NAME=value assignment.
 */

#ifndef VARIABLES_H
#define VARIABLES_H

/* Returns a new string where every $NAME is replaced by its value.
   Undefined variables become an empty string. $? is the last exit status.
   The caller must free() the result. */
char *expand_variables(const char *word);

/* Handles a NAME=value line by updating the shell's environment.
   Returns 0 on success, 1 on error. */
int assign_variable(const char *name, const char *raw_value);

#endif
