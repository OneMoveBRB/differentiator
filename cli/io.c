#define _XOPEN_SOURCE 700

#include "io.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int OpenFile(const char* path, int flags) {
    int fd;
    do {
        fd = open(path, flags);
    } while (fd < 0 && errno == EINTR);

    return fd;
}

static int CloseFile(int fd, int error) {
    if (close(fd) < 0 && error == 0) return errno;

    return error;
}

bool ReadExpression(const char* path, char buffer[MAX_FILE_SIZE + 1]) {
    int fd = path == NULL ? STDIN_FILENO : OpenFile(path, O_RDONLY);
    if (fd < 0) {
        perror(path);
        return false;
    }

    size_t size  = 0;
    int    error = 0;

    while (size <= MAX_FILE_SIZE) {
        ssize_t count = read(fd, buffer + size, MAX_FILE_SIZE + 1 - size);
        if (count < 0) {
            if (errno == EINTR) continue;
            error = errno;
            break;
        }

        if (count == 0) break;
        size += (size_t)count;
    }

    if (path != NULL) error = CloseFile(fd, error);

    const char* source = path == NULL ? "stdin" : path;
    if (error != 0) {
        fprintf(stderr, "Cannot read %s: %s\n", source, strerror(error));
        return false;
    }

    if (size > MAX_FILE_SIZE || memchr(buffer, '\0', size) != NULL) {
        fprintf(stderr, "%s: expected text up to 64 KiB without NUL bytes\n", source);
        return false;
    }

    buffer[size] = '\0';

    return true;
}

static int WriteAll(int fd, const char* data, size_t size) {
    while (size != 0) {
        ssize_t count = write(fd, data, size);
        if (count < 0) {
            if (errno == EINTR) continue;
            return errno;
        }

        if (count == 0) return EIO;

        data += count;
        size -= (size_t)count;
    }

    return 0;
}

static int WriteLine(int fd, const char* result) {
    int error = WriteAll(fd, result, strlen(result));
    if (error != 0) return error;

    return WriteAll(fd, "\n", 1);
}

static int ReplaceFile(const char* path, const char* result) {
    static const char kTemplate[] = ".diff-XXXXXX";

    const char* slash = strrchr(path, '/');
    size_t prefix = slash == NULL ? 0 : (size_t)(slash - path) + 1;

    char* temp = (char*)malloc(prefix + sizeof(kTemplate));
    if (temp == NULL) return ENOMEM;

    memcpy(temp, path, prefix);

    int fd;
    do {
        memcpy(temp + prefix, kTemplate, sizeof(kTemplate));
        fd = mkstemp(temp);
    } while (fd < 0 && errno == EINTR);

    if (fd < 0) {
        int error = errno;
        free(temp);
        return error;
    }

    int error = WriteLine(fd, result);
    if (error == 0) {
        while (fsync(fd) < 0) {
            if (errno == EINTR) continue;
            error = errno;
            break;
        }
    }

    error = CloseFile(fd, error);
    if (error == 0) {
        while (rename(temp, path) < 0) {
            if (errno == EINTR) continue;
            error = errno;
            break;
        }
    }

    if (error != 0) {
        while (unlink(temp) < 0) {
            if (errno == EINTR) continue;
            perror(temp);
            break;
        }
    }

    free(temp);

    return error;
}

static int WriteFile(const char* path, const char* result) {
    struct stat info;
    while (lstat(path, &info) < 0) {
        if (errno == EINTR) continue;
        if (errno == ENOENT) return ReplaceFile(path, result);
        return errno;
    }

    if (S_ISLNK(info.st_mode)) {
        char* target;
        do {
            target = realpath(path, NULL);
        } while (target == NULL && errno == EINTR);
        if (target == NULL) return errno;

        int error = WriteFile(target, result);
        free(target);
        return error;
    }

    if (S_ISREG(info.st_mode)) {
        while (access(path, W_OK) < 0) {
            if (errno != EINTR) return errno;
        }
        return ReplaceFile(path, result);
    }

    if (S_ISDIR(info.st_mode)) return EISDIR;

    // Never rename a temporary file over devices and pipes.
    int fd = OpenFile(path, O_WRONLY);
    if (fd < 0) return errno;

    return CloseFile(fd, WriteLine(fd, result));
}

bool WriteResult(const char* path, const char* result) {
    int error = path == NULL ? WriteLine(STDOUT_FILENO, result) : WriteFile(path, result);
    if (error == 0) return true;

    fprintf(stderr, "Cannot write %s: %s\n", path == NULL ? "stdout" : path, strerror(error));

    return false;
}
