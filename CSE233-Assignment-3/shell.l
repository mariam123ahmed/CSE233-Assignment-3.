/*
 * shell.l
 *
 * Flex scanner (lexical analyser) for minishell.
 *
 * It reads characters from standard input and groups them into tokens:
 *
 *   WORD        command names, arguments and file names
 *   PIPE        |
 *   LESS        <
 *   GREAT       >
 *   GREATGREAT  >>
 *   AMPERSAND   &
 *   ASSIGN      =  (in an assignment such as NAME=value)
 *   NEWLINE     end of the command line
 *
 * Spaces, tabs and comments (# until the end of the line) are ignored.
 * The token numbers come from shell.tab.h, which Bison generates from
 * the %token declarations in shell.y, so both files always agree.
 *
 * How "=" is handled:
 *   Like in bash, "=" is the assignment operator only when the FIRST word
 *   of a line is a valid name followed directly by "=", e.g. COURSE=CSE233.
 *   That line becomes WORD(COURSE) ASSIGN WORD(CSE233).
 *   Anywhere else "=" is a normal character inside a word, so arguments
 *   such as  a=  =  x=y  --color=auto  are passed unchanged.
 *
 *   Two start conditions are used for this:
 *     FIRST_WORD  active at the start of each line; checks for NAME=
 *     AFTER_NAME  active right after NAME; returns "=" as ASSIGN
 */

%{
#include <stdio.h>
#include "command.h"
#include "shell.tab.h"

/* Set to 1 when the end of input (Ctrl-D) is reached */
int reached_eof = 0;

/* 1 when the next token is the first one of a new line */
static int at_line_start = 1;
%}

/* noyywrap: there is only one input stream (stdin)
   nounput/noinput: these flex helpers are not used */
%option noyywrap nounput noinput

/* Exclusive start conditions: only their own rules are active */
%x FIRST_WORD AFTER_NAME

%%

    /* Runs every time yylex() is called: at the start of a line,
       switch to FIRST_WORD to check for an assignment. */
    if (at_line_start) {
        at_line_start = 0;
        BEGIN(FIRST_WORD);
    }

<FIRST_WORD>[ \t\r]+        { /* ignore spaces before the first word */ }

<FIRST_WORD>[A-Za-z_][A-Za-z0-9_]*/"=" {
                        /* NAME directly followed by '=' (the '=' is not
                           consumed here): this line is an assignment */
                        BEGIN(AFTER_NAME);
                        yylval.string = checked_strdup(yytext);
                        return WORD;
                    }

<FIRST_WORD>.|\n    {
                        /* Not an assignment: put the character back and
                           scan the line with the normal rules below */
                        yyless(0);
                        BEGIN(INITIAL);
                    }

<AFTER_NAME>"="     { BEGIN(INITIAL); return ASSIGN; }

[ \t\r]+            { /* ignore spaces and tabs between tokens */ }

#[^\n]*             { /* ignore a comment until the end of the line */ }

\n                  {
                        at_line_start = 1;
                        return NEWLINE;
                    }

">>"                { return GREATGREAT; }
">"                 { return GREAT; }
"<"                 { return LESS; }
"|"                 { return PIPE; }
"&"                 { return AMPERSAND; }

[^ \t\r\n|<>&]+     {
                        /* Any other sequence of characters is a WORD
                           (it may contain '='). A copy is passed to the
                           parser in yylval. */
                        yylval.string = checked_strdup(yytext);
                        return WORD;
                    }

<<EOF>>             {
                        /* The first time end of input is reached, return
                           NEWLINE so that a last line without '\n' is
                           still finished. main.c then sees reached_eof
                           and stops the shell. */
                        if (reached_eof)
                            return 0;
                        reached_eof = 1;
                        return NEWLINE;
                    }

%%
