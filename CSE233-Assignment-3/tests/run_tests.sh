#!/bin/bash
#
# run_tests.sh
#
# Automated tests for minishell. Run with:  make test
#
# Each test sends some command lines to ./minishell through standard input,
# captures everything it prints (stdout and stderr), and compares it with
# the expected text. The real output of every test is also written to
# tests/test_results.log so it can be submitted as evidence.

cd "$(dirname "$0")/.." || exit 1
PROJECT_DIR="$(pwd)"
MINISHELL="$PROJECT_DIR/minishell"
WORK_DIR="$PROJECT_DIR/tests/output"
LOG_FILE="$PROJECT_DIR/tests/test_results.log"

passed=0
failed=0

if [ ! -x "$MINISHELL" ] && [ ! -x "$MINISHELL.exe" ]; then
    echo "minishell is not built. Run make first."
    exit 1
fi

# Some antivirus programs (e.g. on Windows/MSYS2) lock a newly built
# executable for a moment. Wait until the program can actually run.
wait_until_runnable() {
    local attempt

    for attempt in 1 2 3 4 5 6 7 8 9 10; do
        if printf "exit\n" | "$1" > /dev/null 2>&1; then
            return 0
        fi
        sleep 1
    done
}

wait_until_runnable "$MINISHELL"

# Fresh working directory for files created by the tests
rm -rf "$WORK_DIR"
mkdir -p "$WORK_DIR/dir1"
cd "$WORK_DIR" || exit 1
printf 'cherry\nbanana\napple\n' > unsorted.txt
touch dir1/file1 dir1/file2
cp "$PROJECT_DIR/tests/print_args.sh" print_args.sh
chmod +x print_args.sh
seq 1 100000 > big_file.txt

{
    echo "minishell automated test results"
    echo "Date:   $(date)"
    echo "System: $(uname -srm)"
    echo "Compiler: $(gcc --version | head -n 1)"
    echo
} > "$LOG_FILE"

# run_test NAME INPUT EXPECTED_OUTPUT
run_test() {
    local name="$1"
    local input="$2"
    local expected="$3"
    local actual

    actual="$(printf '%s\n' "$input" | HOME="$WORK_DIR" "$MINISHELL" 2>&1)"
    check_result "$name" "$input" "$expected" "$actual"
}

# check_result NAME INPUT EXPECTED ACTUAL
check_result() {
    local name="$1"
    local input="$2"
    local expected="$3"
    local actual="$4"
    local result

    if [ "$actual" == "$expected" ]; then
        result="PASS"
        passed=$((passed + 1))
    else
        result="FAIL"
        failed=$((failed + 1))
    fi

    printf '[%s] %s\n' "$result" "$name"
    {
        echo "==== [$result] $name"
        echo "---- input:"
        echo "$input"
        echo "---- output:"
        echo "$actual"
        if [ "$result" == "FAIL" ]; then
            echo "---- expected:"
            echo "$expected"
        fi
        echo
    } >> "$LOG_FILE"
}

echo "== 1. Shell loop, empty lines and exit"

run_test "empty and whitespace-only lines are ignored" \
"


echo after empty lines" \
"after empty lines"

run_test "end of input (Ctrl-D) without newline exits cleanly" \
"echo last line" \
"last line"

run_test "exit stops the shell immediately" \
"echo before
exit
echo after" \
"before"

actual="$(printf 'exit 7\n' | "$MINISHELL" 2>&1; echo "exit status: $?")"
check_result "exit with a status code" "exit 7" "exit status: 7" "$actual"

run_test "comments are ignored" \
"# this whole line is a comment
echo visible # this part is a comment" \
"visible"

echo "== 2. External commands, arguments and PATH"

run_test "command without arguments" \
"pwd" \
"$WORK_DIR"

run_test "command with several arguments" \
"echo one two three four" \
"one two three four"

run_test "ls with an option and a directory" \
"ls -a dir1" \
".
..
file1
file2"

run_test "program given with a path and arguments (./prog 1 2 3)" \
"./print_args.sh 1 2 3" \
"argument: 1
argument: 2
argument: 3"

run_test "absolute path to a program" \
"/bin/echo absolute path works" \
"absolute path works"

run_test "many arguments (argument list grows)" \
"echo a1 a2 a3 a4 a5 a6 a7 a8 a9 a10 a11 a12 a13 a14 a15 a16 a17 a18 a19 a20" \
"a1 a2 a3 a4 a5 a6 a7 a8 a9 a10 a11 a12 a13 a14 a15 a16 a17 a18 a19 a20"

run_test "arguments containing = are passed unchanged" \
"echo key=value --color=auto
echo a=
echo a = b
echo =" \
"key=value --color=auto
a=
a = b
="

run_test "command not found prints an error and the shell continues" \
"this_command_does_not_exist arg1
echo exit status was \$?
echo shell still running" \
"minishell: this_command_does_not_exist: command not found
exit status was 127
shell still running"

run_test "missing program given with a path" \
"./no_such_program
echo \$?" \
"minishell: ./no_such_program: No such file or directory
127"

run_test "PATH is used to find programs (empty PATH -> not found)" \
"PATH=/this/path/does/not/exist
ls
/bin/ls dir1" \
"minishell: ls: command not found
file1
file2"

run_test "exit status of a failing command" \
"false
echo \$?
true
echo \$?" \
"1
0"

echo "== 3. Built-in commands"

run_test "cd to a directory and pwd" \
"cd dir1
pwd
cd ..
pwd" \
"$WORK_DIR/dir1
$WORK_DIR"

run_test "cd without an argument goes to HOME" \
"cd /
pwd
cd
pwd" \
"/
$WORK_DIR"

run_test "cd to an invalid directory" \
"cd /this_directory_does_not_exist
echo \$?
pwd" \
"minishell: cd: /this_directory_does_not_exist: No such file or directory
1
$WORK_DIR"

run_test "cd to a file that is not a directory" \
"cd unsorted.txt" \
"minishell: cd: unsorted.txt: Not a directory"

run_test "cd with too many arguments" \
"cd dir1 dir2" \
"minishell: cd: too many arguments"

run_test "cd updates the PWD variable" \
"cd dir1
echo \$PWD" \
"$WORK_DIR/dir1"

run_test "exit with a non-numeric argument" \
"exit abc" \
"minishell: exit: abc: numeric argument required"

echo "== 4. Environment variables"

actual="$(printf 'echo $MY_TEST_VARIABLE\nprintenv MY_TEST_VARIABLE\n' | MY_TEST_VARIABLE=inherited "$MINISHELL" 2>&1)"
check_result "environment is inherited (shell and child)" \
'echo $MY_TEST_VARIABLE / printenv MY_TEST_VARIABLE' \
"inherited
inherited" "$actual"

run_test "HOME is expanded" \
"echo \$HOME" \
"$WORK_DIR"

run_test "undefined variable expands to an empty string" \
"echo [\$THIS_VARIABLE_IS_NOT_DEFINED]
echo before \$THIS_VARIABLE_IS_NOT_DEFINED after" \
"[]
before after"

run_test "variable inside a word" \
"echo home=\$HOME/dir1" \
"home=$WORK_DIR/dir1"

run_test "NAME=value assignment is visible to the shell and to children" \
"GREETING=hello
echo \$GREETING world
printenv GREETING" \
"hello world
hello"

run_test "assignment value can use another variable" \
"FOLDER=\$HOME/dir1
ls \$FOLDER" \
"file1
file2"

run_test "assignment with an empty value and a value containing =" \
"EMPTY=
echo [\$EMPTY]
PAIR=b=c
echo \$PAIR" \
"[]
b=c"

run_test "invalid name is not an assignment (treated as a command)" \
"1abc=5" \
"minishell: 1abc=5: command not found"

echo "== 5. Redirection"

run_test "output redirection > creates a file" \
"echo first line > out.txt
cat out.txt" \
"first line"

run_test "output redirection > truncates an existing file" \
"echo old text > trunc.txt
echo new > trunc.txt
cat trunc.txt" \
"new"

run_test "append redirection >> adds to the end" \
"echo line one > append.txt
echo line two >> append.txt
echo line three >> append.txt
cat append.txt" \
"line one
line two
line three"

run_test "append redirection >> creates a missing file" \
"echo created >> created_by_append.txt
cat created_by_append.txt" \
"created"

run_test "input redirection <" \
"sort < unsorted.txt" \
"apple
banana
cherry"

run_test "input and output redirection together" \
"sort < unsorted.txt > sorted.txt
cat sorted.txt" \
"apple
banana
cherry"

run_test "redirection of a built-in (pwd > file)" \
"pwd > pwd.txt
cat pwd.txt" \
"$WORK_DIR"

run_test "redirection target from a variable" \
"echo via variable > \$HOME/var_target.txt
cat var_target.txt" \
"via variable"

run_test "missing input file" \
"cat < missing_file.txt
echo \$?
echo still running" \
"minishell: missing_file.txt: No such file or directory
1
still running"

run_test "output file in a missing directory" \
"echo text > /no_such_directory/file.txt" \
"minishell: /no_such_directory/file.txt: No such file or directory"

run_test "missing file name after >" \
"ls >
echo recovered" \
"minishell: syntax error, unexpected newline, expecting word
recovered"

run_test "missing file name after <" \
"cat <
echo recovered" \
"minishell: syntax error, unexpected newline, expecting word
recovered"

run_test "missing file name after >>" \
"echo hi >>
echo recovered" \
"minishell: syntax error, unexpected newline, expecting word
recovered"

echo "== 6. Pipelines"

run_test "simple pipeline" \
"echo hello pipe | tr a-z A-Z" \
"HELLO PIPE"

run_test "pipeline with arguments on both sides" \
"ls -a dir1 | grep file" \
"file1
file2"

run_test "built-in in a pipeline (pwd | cat)" \
"pwd | cat" \
"$WORK_DIR"

run_test "pipeline with input redirection" \
"sort < unsorted.txt | head -n 1" \
"apple"

run_test "pipeline with output redirection" \
"cat unsorted.txt | sort > piped.txt
cat piped.txt" \
"apple
banana
cherry"

run_test "pipeline with both redirections" \
"sort < unsorted.txt | wc -l > count.txt
sort < unsorted.txt | wc -l >> count.txt
cat count.txt" \
"3
3"

run_test "pipeline where the first command fails" \
"this_command_does_not_exist | wc -l" \
"minishell: this_command_does_not_exist: command not found
0"

run_test "large output through a pipe (no deadlock)" \
"seq 1 200000 | wc -l
cat big_file.txt | tail -n 1" \
"200000
100000"

run_test "reader exits early (yes | head)" \
"yes | head -n 3
echo done" \
"y
y
y
done"

run_test "more than one pipe is rejected" \
"echo a | cat | cat
echo recovered" \
"minishell: syntax error, unexpected |, expecting & or newline
recovered"

echo "== 7. Syntax errors and recovery"

run_test "pipe at the start of a line" \
"| ls
echo recovered" \
"minishell: syntax error, unexpected |, expecting word or newline
recovered"

run_test "pipe at the end of a line" \
"ls |
echo recovered" \
"minishell: syntax error, unexpected newline, expecting word
recovered"

run_test "two pipes in a row" \
"ls | | wc
echo recovered" \
"minishell: syntax error, unexpected |, expecting word
recovered"

run_test "redirection followed by an operator" \
"ls > | wc
echo recovered" \
"minishell: syntax error, unexpected |, expecting word
recovered"

run_test "lone ampersand" \
"&
echo recovered" \
"minishell: syntax error, unexpected &, expecting word or newline
recovered"

run_test "several errors in a row" \
"|
>
<<
echo recovered" \
"minishell: syntax error, unexpected |, expecting word or newline
minishell: syntax error, unexpected >, expecting word or newline
minishell: syntax error, unexpected <, expecting word or newline
recovered"

echo "== 8. Background (optional feature)"

actual="$(printf 'sleep 0.2 &\nsleep 1\necho next\n' | "$MINISHELL" 2>&1 \
          | sed -E 's/[0-9]+/PID/')"
check_result "background command and later notice" \
"sleep 0.2 & / sleep 1 / echo next" \
"[PID]
[PID] done
next" "$actual"

echo "== 9. Resource usage"

# The same session lists its open file descriptors before and after
# 300 pipelines/redirections. ls inherits the shell's descriptors, so if
# the shell leaked any, the second list would be longer.
{
    echo "ls /proc/self/fd > fd_before.txt"
    for i in $(seq 1 100); do
        echo "echo line \$HOME | cat > /dev/null"
        echo "cat < unsorted.txt >> /dev/null"
        echo "pwd > /dev/null"
        echo "| bad syntax"
    done
    echo "ls /proc/self/fd > fd_after.txt"
} > repeated_commands.txt
"$MINISHELL" < repeated_commands.txt > /dev/null 2>&1
if [ -s fd_before.txt ] && [ "$(cat fd_before.txt)" == "$(cat fd_after.txt)" ]; then
    actual="same open file descriptors: $(tr '\n' ' ' < fd_after.txt)"
else
    actual="file descriptors changed: before=$(tr '\n' ' ' < fd_before.txt) after=$(tr '\n' ' ' < fd_after.txt)"
fi
check_result "no file descriptor leak after 400 commands" \
"(see tests/output/repeated_commands.txt)" \
"same open file descriptors: $(tr '\n' ' ' < fd_before.txt)" "$actual"

# Build a second copy of minishell that counts malloc/free calls
# (see tests/leak_check.h and tests/leak_check.c) and run many commands.
LEAK_BINARY="$WORK_DIR/minishell_leak_check"
if ( cd "$PROJECT_DIR" && \
     gcc -Wall -c tests/leak_check.c -o "$WORK_DIR/leak_check.o" && \
     gcc -Wall -include tests/leak_check.h \
       -o "$LEAK_BINARY" "$WORK_DIR/leak_check.o" main.c executor.c builtins.c \
       variables.c command.c shell.tab.c lex.yy.c )
then
    wait_until_runnable "$LEAK_BINARY"
    {
        for i in $(seq 1 200); do
            echo "echo a b c \$HOME \$UNDEFINED | cat > /dev/null"
            echo "sort < unsorted.txt > /dev/null"
            echo "VARIABLE_\$?=value\$HOME"
            echo "LEAK_VARIABLE=x=\$HOME"
            echo "echo a= = b=c"
            echo "cd dir1"
            echo "cd .."
            echo "ls > | bad syntax"
            echo "a | b | c"
            echo "nonexistent_command_\$?"
            echo "echo --opt=1 x=y=z >> /dev/null &"
        done
        echo "exit"
    } > leak_commands.txt
    # Retry if an antivirus program still blocks the new executable
    for attempt in $(seq 1 15); do
        actual="$("$LEAK_BINARY" < leak_commands.txt 2>&1 > /dev/null | grep -E "leak_check|Permission denied")"
        [[ "$actual" != *"Permission denied"* ]] && break
        sleep 2
    done
    check_result "no memory leak after 2200 commands (malloc/free counter)" \
    "(see tests/output/leak_commands.txt)" \
    "leak_check: 0 blocks still allocated" "$actual"
else
    echo "[SKIP] memory leak counter (could not be compiled)"
    echo "==== [SKIP] memory leak counter could not be compiled" >> "$LOG_FILE"
fi

# valgrind is used too when it is installed (usually on Linux)
if command -v valgrind > /dev/null 2>&1; then
    valgrind --leak-check=full --error-exitcode=99 --log-file=valgrind.log \
        "$MINISHELL" < leak_commands.txt > /dev/null 2>&1
    actual="$(grep -E 'definitely lost|ERROR SUMMARY' valgrind.log | sed 's/==[0-9]*==//')"
    if grep -q "ERROR SUMMARY: 0 errors" valgrind.log; then
        check_result "valgrind reports no errors" "(leak_commands.txt)" "$actual" "$actual"
    else
        check_result "valgrind reports no errors" "(leak_commands.txt)" "ERROR SUMMARY: 0 errors" "$actual"
    fi
else
    echo "[SKIP] valgrind is not installed"
    echo "==== [SKIP] valgrind is not installed on this system" >> "$LOG_FILE"
fi

echo
echo "Passed: $passed   Failed: $failed"
echo "Full log: tests/test_results.log"
{
    echo "==== SUMMARY"
    echo "Passed: $passed   Failed: $failed"
} >> "$LOG_FILE"

[ "$failed" -eq 0 ]
