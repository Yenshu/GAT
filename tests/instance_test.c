/*
 * Single-instance lock checks, no audio devices needed:
 *  - the first acquire holds the lock
 *  - a second acquire in the same process is refused
 *  - release() frees it again
 */
#include "test_util.h"

#include "platform/instance.h"

#include <stdio.h>

int main(void)
{
    CHECK(instance_acquire() == 1, "first instance_acquire() refused");
    CHECK(instance_acquire() == 0, "second instance_acquire() not refused");
    instance_release();
    instance_release(); /* idempotent */
    CHECK(instance_acquire() == 1, "acquire after release refused");
    instance_release();

    TEST_SUMMARY("instance");
    printf("instance: single-instance lock OK\n");
    return 0;
}
