#ifndef DIFF_ERROR_H
#define DIFF_ERROR_H

#include "differentiator/differentiator.h"

void DiffClearError(void);
void DiffSetError(DiffErrorCode code, size_t position, const char* message);

#endif /* DIFF_ERROR_H */
