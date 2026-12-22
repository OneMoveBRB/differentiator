#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <gtest/gtest.h>

extern "C" {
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

} // extern "C"

class FileIO : public testing::Test {
protected:
    char path[sizeof("test-io-XXXXXX")] = "test-io-XXXXXX";

    void SetUp() override {
        int fd = mkstemp(path);
        ASSERT_GE(fd, 0);
        ASSERT_EQ(0, close(fd));

        gReadCalls  = 0;
        gWriteCalls = 0;
        gSyncCalls  = 0;
        ASSERT_TRUE(WriteResult(path, "(2*x)"));
    }

    void TearDown() override {
        unlink(path);
    }

    void CheckContents() {
        char buffer[MAX_FILE_SIZE + 1];
        ASSERT_TRUE(ReadExpression(path, buffer));
        EXPECT_STREQ("(2*x)\n", buffer);
    }
};

TEST_F(FileIO, RetriesInterruptionsAndShortTransfers) {
    CheckContents();
    EXPECT_GE(gReadCalls, 4);
    EXPECT_GE(gWriteCalls, 5);
    EXPECT_EQ(gSyncCalls, 2);
}

TEST_F(FileIO, PreservesOriginalOnFailure) {
    for (bool* failure : {&gFailWrite, &gFailSync, &gFailClose}) {
        *failure = true;
        bool success = WriteResult(path, "discard");
        *failure = false;

        EXPECT_FALSE(success);
        CheckContents();
    }
}
