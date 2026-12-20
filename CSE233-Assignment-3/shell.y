/*
 * shell.y
 *
 * Bison parser (syntactic analyser) for minishell.
 *
 * Each call to yyparse() reads exactly ONE command line from the scanner
 * and builds a struct command_line (see command.h). Nothing is executed
 * here: the finished structure is stored in parsed_line and main.c gives
 * it to the executor.
 *
 * Grammar (one line):
 *
 *   (The scanner returns ASSIGN only for NAME= at the start of a line.)
 *
 *   line           : NEWLINE                          (empty line)
 *                  | pipeline NEWLINE
 *                  | pipeline AMPERSAND NEWLINE       (background)
 *                  | WORD ASSIGN WORD NEWLINE         (NAME=value)
 *                  | WORD ASSIGN NEWLINE              (NAME=)
 *                  | error NEWLINE                    (syntax error)
 *
 *   pipeline       : simple_command
 *                  | simple_command PIPE simple_command
 *
 *   simple_command : WORD
 *                  | simple_command WORD
 *                  | simple_command LESS WORD
 *                  | simple_command GREAT WORD
 *                  | simple_command GREATGREAT WORD
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include "command.h"

int yylex(void);
void yyerror(const char *message);

/* The result of the last call to yyparse(). NULL if the line was empty
   or had a syntax error. */
struct command_line *parsed_line = NULL;
%}

/* Print messages such as: syntax error, unexpected |, expecting word */
%define parse.error verbose

/* Semantic values: a token or rule can carry a string or a structure */
%union {
    char *string;
    struct simple_command *command;
    struct command_line *line;
}

/* These declarations generate shell.tab.h, which shell.l includes */
%token <string> WORD "word"
%token PIPE        "|"
%token LESS        "<"
%token GREAT       ">"
%token GREATGREAT  ">>"
%token AMPERSAND   "&"
%token ASSIGN      "="
%token NEWLINE     "newline"

%type <command> simple_command
%type <line>    pipeline

/* If a syntax error happens, Bison throws away the partly built values.
   These destructors free them so that bad input does not leak memory. */
%destructor { free($$); } <string>
%destructor { free_simple_command($$); } <command>
%destructor { free_command_line($$); } <line>

%%

line:
      NEWLINE
        { parsed_line = NULL; YYACCEPT; }
    | pipeline NEWLINE
        { parsed_line = $1; YYACCEPT; }
    | pipeline AMPERSAND NEWLINE
        { $1->background = 1; parsed_line = $1; YYACCEPT; }
    | WORD ASSIGN WORD NEWLINE
        { parsed_line = create_assignment($1, $3); YYACCEPT; }
    | WORD ASSIGN NEWLINE
        { parsed_line = create_assignment($1, checked_strdup("")); YYACCEPT; }
    | error NEWLINE
        {
            /* yyerror() has already printed the message. Skip the rest
               of the line and return to the prompt. */
            yyerrok;
            parsed_line = NULL;
            YYACCEPT;
        }
    ;

pipeline:
      simple_command
        { $$ = create_pipeline($1, NULL); }
    | simple_command PIPE simple_command
        { $$ = create_pipeline($1, $3); }
    ;

simple_command:
      WORD
        { $$ = create_simple_command($1); }
    | simple_command WORD
        { add_argument($1, $2); $$ = $1; }
    | simple_command LESS WORD
        { set_input_file($1, $3); $$ = $1; }
    | simple_command GREAT WORD
        { set_output_file($1, $3, 0); $$ = $1; }
    | simple_command GREATGREAT WORD
        { set_output_file($1, $3, 1); $$ = $1; }
    ;

%%

/* Called by Bison when the input does not match the grammar */
void yyerror(const char *message)
{
    fprintf(stderr, "minishell: %s\n", message);
}
