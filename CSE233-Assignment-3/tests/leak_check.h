/*
 * leak_check.h
 *
 * Used only by tests/run_tests.sh, never by the normal build.
 * The test script compiles a second copy of minishell with
 *     gcc -include tests/leak_check.h ...
 * so every malloc/realloc/free call in minishell's code (including the
 * Flex and Bison generated code) is replaced by a counting version
 * from tests/leak_check.c.
 */

#ifndef LEAK_CHECK_H
#define LEAK_CHECK_H

#include <stddef.h>

void *leak_malloc(size_t size);
void *leak_realloc(void *pointer, size_t size);
void leak_free(void *pointer);

#define malloc(size) leak_malloc(size)
#define realloc(pointer, size) leak_realloc(pointer, size)
#define free(pointer) leak_free(pointer)

#endif
