#ifndef CLI_IO_H
#define CLI_IO_H

#include <stdbool.h>

enum { MAX_FILE_SIZE = 64 * 1024 };

bool ReadExpression(const char* path, char buffer[MAX_FILE_SIZE + 1]);
bool WriteResult(const char* path, const char* result);

#endif /* CLI_IO_H */
