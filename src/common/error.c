#include "common/error.h"

static _Thread_local DiffError gLastError = {DIFF_OK, DIFF_NO_POSITION, "Success"};

DiffError DiffGetLastError(void) {
    return gLastError;
}

void DiffClearError(void) {
    gLastError = (DiffError){DIFF_OK, DIFF_NO_POSITION, "Success"};
}

void DiffSetError(DiffErrorCode code, size_t position, const char* message) {
    if (gLastError.code == DIFF_OK) {
        gLastError = (DiffError){code, position, message};
    }
}
