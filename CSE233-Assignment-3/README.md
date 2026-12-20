# CSE233 - Assignment 3

## Description

Operating Systems - Assignment 3: Mini Shell.

This project implements `minishell`, a small Bash-like shell
written in C. Command lines are split into tokens by a Flex
scanner, parsed by a Bison grammar into a command structure,
and then executed with POSIX system calls such as fork(),
execvp(), waitpid(), pipe(), dup2(), open() and close().

## Requirements

- Linux (or another POSIX system)
- GCC (GNU Compiler Collection)
- GNU Make
- Flex
- Bison

On Ubuntu / GitHub Codespaces:

```bash
sudo apt install build-essential flex bison
```

## Project Files

| File | Description |
| --- | --- |
| shell.l | Flex scanner: turns the input into tokens |
| shell.y | Bison parser: grammar that builds the command structure |
| command.h / command.c | Shared command structures and their create/free functions |
| main.c | Prompt and main loop |
| executor.h / executor.c | Runs commands: fork, execvp, pipe, dup2, redirection |
| builtins.h / builtins.c | Built-in commands: cd, pwd, exit |
| variables.h / variables.c | $VAR expansion and NAME=value assignment |
| Makefile | Builds, runs, tests and cleans the project |
| code_explanation.txt | Explanation of the code |
| theory_answers.pdf | Theoretical part of the assignment |
| tests/run_tests.sh | Automated tests (run with make test) |
| tests/test_results.log | Real output of the last test run |
| tests/demo/ | Command lists used for the demonstration sessions |
| tests/demo_session.sh | Replays a command list into minishell on a terminal |
| tests/leak_check.c / .h | Memory leak counter used only by the tests |
| tests/print_args.sh | Small helper program used to test arguments |
| logs/ | Real terminal transcripts of the demonstrations |
| screenshots/ | Screenshots of the build, the demos and the tests |

## Installation

Clone the repository:

```bash
git clone https://github.com/mariam123ahmed/CSE233-Assignment-3.git
cd CSE233-Assignment-3
```

## Usage

Build the shell:

```bash
make
```

Run the shell:

```bash
make run
```

or

```bash
./minishell
```

Run the automated tests:

```bash
make test
```

Remove the generated files:

```bash
make clean
```

Leave the shell with `exit` (or `exit N`) or by pressing Ctrl-D.

## Implemented Features

Required features:

- Prompt `minishell> ` and a loop that reads one command line at a time
- Clean exit with `exit` or Ctrl-D (end of file)
- Empty lines and whitespace-only lines are ignored
- External commands with arguments, using fork() and execvp()
- Programs are found through the PATH variable (names without `/`)
- Error message for commands that cannot be found or executed
- Built-in commands `cd [dir]`, `pwd` and `exit`, run inside the shell
- Environment inherited from the parent process
- `$VAR` expansion (undefined variables become an empty string)
- Input redirection `<`, output redirection `>` and append `>>`
- A single pipeline `cmd1 | cmd2` with two child processes
- Redirections can be combined with a pipeline
- Clear messages for syntax errors, failed cd and bad redirection files
- The shell recovers after any error and keeps reading commands
- Flex scanner with the tokens WORD, `|`, `<`, `>`, `>>`, `&`, `=`
  and NEWLINE (`=` is the ASSIGN token in `NAME=value` at the start of
  a line; elsewhere it is a normal character, e.g. `--color=auto`)
- Bison grammar that builds a command structure (nothing is executed
  inside the parser actions)

Extra (optional) features:

- `NAME=value` assignment, stored in the environment with setenv()
- `$?` gives the exit status of the last command
- `cd` with no argument goes to `$HOME`; `cd` updates `$PWD`
- `exit N` leaves the shell with status N
- `cmd &` runs a command in the background; finished background
  processes are reported before the next prompt
- Comments: everything after `#` at the start of a word is ignored
- Built-ins also work with redirections (`pwd > file`) and inside a
  pipeline (`pwd | cat`)

## Example Commands

```
minishell> ls -l /tmp
minishell> ./tests/print_args.sh 1 2 3
minishell> cd /tmp
minishell> pwd
minishell> echo $HOME $UNDEFINED_VARIABLE
minishell> COURSE=CSE233
minishell> echo course is $COURSE
minishell> echo first line > notes.txt
minishell> echo second line >> notes.txt
minishell> sort < notes.txt
minishell> ls | wc -l
minishell> sort < notes.txt | head -n 1 > first.txt
minishell> sleep 5 &
minishell> exit
```

## Testing

`make test` runs 63 automated tests that compare the real output of
minishell with the expected output. They cover commands and arguments,
PATH lookup, built-ins, environment variables, all redirections,
pipelines, missing files, syntax errors, large pipeline output, file
descriptor leaks and memory leaks. The real output of each test is
saved in `tests/test_results.log`.

The tests and demonstrations in this folder were run on Windows 11
with MSYS2 (a POSIX environment that provides fork, execvp, pipe and
dup2), GCC 16.2.0, Flex 2.6.4 and Bison 3.8.2. valgrind is not
available there, so memory was checked with the malloc/free counter
in `tests/leak_check.c`. When valgrind is installed (for example on
Ubuntu), `make test` also runs it automatically.

## Screenshots

Screenshots of the build, each demonstration and the test run are
available in the [screenshots](screenshots/) folder. The full text of
each demonstration session is in the [logs](logs/) folder.

## Known Limitations

- Only one pipe is supported (`cmd1 | cmd2`); `a | b | c` gives a
  syntax error.
- Quotes (`"..."`, `'...'`) and escape characters are not supported;
  quote characters are treated as normal characters.
- `NAME=value` must be alone on a line (`NAME=value cmd` is not supported).
- A command must start with a word; a line that starts with a
  redirection such as `< file cat` is not supported.
- If the same redirection is given twice, only the last one is used.
- `~`, `${VAR}`, wildcards (`*`), `;`, `&&` and `||` are not supported.
- Ctrl-C is not handled; it stops the shell together with the
  running command.
- Background jobs have no job control (`jobs`, `fg`, `bg`).

## Contributing

This is an individual university assignment.
External contributions are not accepted.

## Acknowledgments

CSE233 - Operating Systems.
Assignment 3: Mini Shell.
Alamein International University.
