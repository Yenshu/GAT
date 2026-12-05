#ifndef GAT_INSTANCE_H
#define GAT_INSTANCE_H

/*
 * Single-instance lock for GimmickAudioTool: only one copy of the app may run
 * at a time. Per-OS implementations live in instance_win32.c (named mutex)
 * and instance_posix.c (flock on a lock file in the runtime dir). Called from the main/UI thread only, before
 * streaming starts.
 */

/*
 * Nonzero when this is the first instance; the lock is then held until
 * instance_release() or process exit. 0 when another instance (or this
 * process, on a repeated call) already holds it. Unexpected internal
 * errors (no writable runtime dir, ...) fail open and let the app run.
 */
int instance_acquire(void);

/* Drops the lock early; harmless when it was never acquired. */
void instance_release(void);

#endif
