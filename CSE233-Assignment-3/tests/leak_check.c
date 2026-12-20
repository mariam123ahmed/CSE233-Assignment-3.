/*
 * leak_check.c
 *
 * A small memory leak checker used only by tests/run_tests.sh.
 * It is NOT part of the minishell program itself.
 *
 * tests/leak_check.h renames malloc(), realloc() and free() in minishell's
 * source files to the counting functions below. Each function updates a
 * counter of blocks that are still allocated and then calls the real
 * C library function.
 *
 * When minishell exits normally, report_leaks() prints how many blocks
 * were never freed. A program without leaks prints 0.
 */

#include <stdio.h>
#include <stdlib.h>

static long live_blocks = 0;

void *leak_malloc(size_t size)
{
    void *pointer = malloc(size);

    if (pointer != NULL)
        live_blocks++;
    return pointer;
}

void *leak_realloc(void *pointer, size_t size)
{
    void *new_pointer = realloc(pointer, size);

    /* realloc(NULL, size) behaves like malloc(size) */
    if (pointer == NULL && new_pointer != NULL)
        live_blocks++;
    return new_pointer;
}

void leak_free(void *pointer)
{
    if (pointer != NULL)
        live_blocks--;
    free(pointer);
}

static void report_leaks(void)
{
    fprintf(stderr, "leak_check: %ld blocks still allocated\n", live_blocks);
}

/* Runs before main() and asks the C library to call report_leaks()
   when the program exits normally (after main returns). */
__attribute__((constructor))
static void register_report(void)
{
    atexit(report_leaks);
}
