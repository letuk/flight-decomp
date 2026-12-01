#include "Memory.h"

#include <malloc.h>
#include <string.h>

enum {
    MEMFLAG_RETURN_NULL_ON_FAILURE = 0x2
};

// Original: Flight.exe 0x00401010
// FUNCTION: FLIGHT 0x00401010
void* Mem_AllocZeroed(size_t size)
{
    if (g_memSystem == NULL) {
        Mem_Init();
    }

    void* block = _aligned_malloc(size, 8);
    if (block == NULL) {
        if (g_memFlags & MEMFLAG_RETURN_NULL_ON_FAILURE) {
            return NULL;
        }
        // Out of memory is fatal: fault on a recognizable address pattern.
        *static_cast<volatile unsigned*>(block) = 0xBAADF00D;
    }
    memset(block, 0, size);
    return block;
}
