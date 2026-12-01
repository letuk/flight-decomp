// Reconstruction-only placeholders for code and data outside the reconstructed
// scope. They exist so the image links; none of them corresponds to original
// source. This file is compiled without /GL so that link-time code generation
// cannot inline these bodies or propagate their values into reconstructed code.

#include "../engine/Memory.h"

// Placeholder for Flight.exe 0x0148425c (memory system pointer).
void* g_memSystem = 0;

// Placeholder for Flight.exe 0x01484580 (memory system flags).
unsigned g_memFlags = 0;

// Placeholder for Flight.exe 0x00a59c20 (memory system initialization).
void Mem_Init()
{
}
