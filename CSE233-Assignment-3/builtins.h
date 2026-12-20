/*
 * builtins.h
 *
 * Built-in commands: cd, pwd and exit.
 * They run inside the shell process itself, not through execvp().
 */

#ifndef BUILTINS_H
#define BUILTINS_H

/* Set to 1 by the exit built-in. main.c checks it after each line. */
extern int exit_requested;

/* Returns 1 if name is cd, pwd or exit */
int is_builtin(const char *name);

/* Runs a built-in command. arguments is NULL-terminated.
   Returns the exit status (0 = success). */
int run_builtin(char **arguments);

#endif
