#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "io.h"

ssize_t __real_read(int fd, void* buffer, size_t size);
ssize_t __real_write(int fd, const void* buffer, size_t size);
int     __real_fsync(int fd);
int     __real_close(int fd);

static int  gReadCalls  = 0;
static int  gWriteCalls = 0;
static int  gSyncCalls  = 0;
static bool gFailWrite  = false;
static bool gFailSync   = false;
static bool gFailClose  = false;

ssize_t __wrap_read(int fd, void* buffer, size_t size) {
    if (++gReadCalls == 1) {
        errno = EINTR;
        return -1;
    }

    return __real_read(fd, buffer, size > 2 ? 2 : size);
}

ssize_t __wrap_write(int fd, const void* buffer, size_t size) {
    if (++gWriteCalls == 2) {
        errno = EINTR;
        return -1;
    }

    if (gFailWrite) {
        errno = ENOSPC;
        return -1;
    }

    return __real_write(fd, buffer, size > 2 ? 2 : size);
}

int __wrap_fsync(int fd) {
    if (++gSyncCalls == 1 || gFailSync) {
        errno = gFailSync ? EIO : EINTR;
        return -1;
    }

    return __real_fsync(fd);
}

int __wrap_close(int fd) {
    int status = __real_close(fd);
    if (gFailClose) {
        errno = EIO;
        return -1;
    }

    return status;
}

int main(void) {
    char path[] = "test-io-XXXXXX";
    int fd = mkstemp(path);
    if (fd < 0 || close(fd) < 0) return 1;

    char buffer[MAX_FILE_SIZE + 1];
    int status = 1;

    if (!WriteResult(path, "(2*x)")) goto cleanup;
    if (!ReadExpression(path, buffer) || strcmp(buffer, "(2*x)\n") != 0) goto cleanup;
    if (gReadCalls < 4 || gWriteCalls < 5 || gSyncCalls != 2) goto cleanup;

    gFailWrite = true;
    if (WriteResult(path, "discard")) goto cleanup;
    gFailWrite = false;

    gFailSync = true;
    if (WriteResult(path, "discard")) goto cleanup;
    gFailSync = false;

    gFailClose = true;
    if (WriteResult(path, "discard")) goto cleanup;
    gFailClose = false;

    if (!ReadExpression(path, buffer) || strcmp(buffer, "(2*x)\n") != 0) goto cleanup;
    status = 0;

cleanup:
    unlink(path);
    return status;
}
