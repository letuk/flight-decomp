#ifndef ENGINE_MEMORY_H
#define ENGINE_MEMORY_H

#include <stddef.h>
#include <malloc.h>
#include <windows.h>
#include <string.h>

// Engine heap entry points. The allocator hands out zero-filled blocks from
// _aligned_malloc (8-byte alignment); blocks are released with _aligned_free.

// Memory system state (reconstructed names).
extern HANDLE g_memHeap;      // private heap, destroyed with the last reference
extern void* g_memSystem;     // non-NULL once Mem_Init has run
extern LONG g_memRefCount;    // references held by subsystems
extern unsigned g_memFlags;   // bit 1: return NULL on allocation failure instead of faulting

void Mem_Init();

enum {
    MEMFLAG_RETURN_NULL_ON_FAILURE = 0x2
};

// Allocates `size` bytes, zero-filled. Initializes the memory system on first use.
// The out-of-line copy is emitted with FlightApp.cpp (first user in link order).
// Original: Flight.exe 0x00401010
// FUNCTION: FLIGHT 0x00401010
inline void* Mem_AllocZeroed(size_t size)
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

// Drops one memory system reference and tears the system down with the last one.
inline void Mem_Release()
{
    if (--g_memRefCount == 0) {
        if (HeapDestroy(g_memHeap)) {
            g_memHeap = NULL;
        }
        g_memSystem = NULL;
    }
}

// The engine replaces the global allocation operators. The out-of-line copy
// of operator delete is Flight.exe 0x00401070.
inline void* operator new(size_t size)
{
    return Mem_AllocZeroed(size);
}

inline void operator delete(void* block)
{
    if (block != NULL) {
        _aligned_free(block);
    }
}

#endif // ENGINE_MEMORY_H
