/*
 * executor.h
 *
 * Executes a parsed command line using fork, execvp, pipe, dup2,
 * open, close and waitpid.
 */

#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "command.h"

/* Exit status of the last command (used by $? and by exit) */
extern int last_exit_status;

/* Runs one command line built by the parser */
void execute_command_line(struct command_line *line);

/* Collects finished background processes so they do not stay zombies */
void reap_background_processes(void);

#endif
