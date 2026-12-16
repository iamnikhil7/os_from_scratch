#ifndef __MEMORY_H
#define __MEMORY_H
#include "types.hpp"

// A simple heap: one big region split into blocks, each with a small header.
// malloc walks the list for the first free block that's big enough (first
// fit) and splits it. free marks a block free and merges it with free
// neighbours so the heap doesn't fall apart into tiny pieces.

struct MemoryStats
{
    uint32_t total;
    uint32_t used;
    uint32_t free;
    uint32_t blocks;
    uint32_t freeBlocks;
};

namespace Memory
{
    void Init(uint32_t start, uint32_t size);
    void* Allocate(uint32_t size);
    void Free(void* pointer);
    MemoryStats Stats();
    uint32_t HeapStart();
}

void* operator new(unsigned int size);
void* operator new[](unsigned int size);
void operator delete(void* p);
void operator delete[](void* p);
void operator delete(void* p, unsigned int size);
void operator delete[](void* p, unsigned int size);

#endif
