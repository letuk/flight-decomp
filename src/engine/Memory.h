#ifndef ENGINE_MEMORY_H
#define ENGINE_MEMORY_H

#include <stddef.h>

// Engine heap entry points. The allocator hands out zero-filled blocks from
// _aligned_malloc (8-byte alignment); blocks are released with _aligned_free.

// Allocates `size` bytes, zero-filled. Initializes the memory system on first use.
void* Mem_AllocZeroed(size_t size);

// Memory system state (reconstructed names).
extern void* g_memSystem;     // non-NULL once Mem_Init has run
extern unsigned g_memFlags;   // bit 1: return NULL on allocation failure instead of faulting

void Mem_Init();

#endif // ENGINE_MEMORY_H
