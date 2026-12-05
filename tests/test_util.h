#ifndef GAT_TEST_UTIL_H
#define GAT_TEST_UTIL_H

/*
 * Shared scaffolding for the small ctest programs: a CHECK that reports and
 * keeps going, env/process shims, and the g_failures summary. Include it
 * first - the _POSIX_C_SOURCE prelude must precede system headers.
 * pcm_test.h does not use this file: its CHECK prints __FILE__:__LINE__ and
 * returns from the test function, a different contract.
 */

#ifndef _WIN32
/* setenv()/rmdir()/getpid() are POSIX.1; -std=c11 hides them without a
 * feature level. */
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h> /* _rmdir */
#define set_env(name, val) _putenv_s(name, val)
#define rm_dir _rmdir
#define process_id() (unsigned long)GetCurrentProcessId()
#else
#include <unistd.h>
#define set_env(name, val) setenv(name, val, 1)
#define rm_dir rmdir
#define process_id() (unsigned long)getpid()
#endif

static int g_failures;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            g_failures++; \
            printf("FAIL: " __VA_ARGS__); \
            putchar('\n'); \
        } \
    } while (0)

/* Exits 1 when a CHECK failed; put it before the success printf in main. */
#define TEST_SUMMARY(name) \
    do { \
        if (g_failures) { \
            printf("%d " name " test(s) failed\n", g_failures); \
            return 1; \
        } \
    } while (0)

#endif
