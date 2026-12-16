#include "memory.hpp"

struct Block
{
    uint32_t size;  // bytes after the header
    bool free;
    Block* next;
    Block* prev;
};

static Block* first = 0;
static uint32_t heapStart = 0;
static uint32_t heapSize = 0;

static const uint32_t MIN_SPLIT = 16;

namespace Memory
{
    void Init(uint32_t start, uint32_t size)
    {
        heapStart = start;
        heapSize = size;
        first = (Block*)start;
        first->size = size - sizeof(Block);
        first->free = true;
        first->next = 0;
        first->prev = 0;
    }

    void* Allocate(uint32_t size)
    {
        if (size == 0 || !first) return 0;
        size = (size + 7) & ~7u;  // keep everything 8-byte aligned

        for (Block* b = first; b; b = b->next)
        {
            if (!b->free || b->size < size) continue;

            // Split off the rest if it's big enough to be useful.
            if (b->size >= size + sizeof(Block) + MIN_SPLIT)
            {
                Block* rest = (Block*)((uint8_t*)b + sizeof(Block) + size);
                rest->size = b->size - size - sizeof(Block);
                rest->free = true;
                rest->next = b->next;
                rest->prev = b;
                if (b->next) b->next->prev = rest;
                b->next = rest;
                b->size = size;
            }
            b->free = false;
            return (uint8_t*)b + sizeof(Block);
        }
        return 0;  // out of memory
    }

    void Free(void* pointer)
    {
        if (!pointer) return;
        Block* b = (Block*)((uint8_t*)pointer - sizeof(Block));
        b->free = true;

        // Merge with the next block, then with the previous one.
        if (b->next && b->next->free)
        {
            b->size += sizeof(Block) + b->next->size;
            b->next = b->next->next;
            if (b->next) b->next->prev = b;
        }
        if (b->prev && b->prev->free)
        {
            Block* p = b->prev;
            p->size += sizeof(Block) + b->size;
            p->next = b->next;
            if (b->next) b->next->prev = p;
        }
    }

    MemoryStats Stats()
    {
        MemoryStats s = { heapSize, 0, 0, 0, 0 };
        for (Block* b = first; b; b = b->next)
        {
            s.blocks++;
            if (b->free) { s.free += b->size; s.freeBlocks++; }
            else s.used += b->size;
        }
        return s;
    }

    uint32_t HeapStart() { return heapStart; }
}

void* operator new(unsigned int size) { return Memory::Allocate(size); }
void* operator new[](unsigned int size) { return Memory::Allocate(size); }
void operator delete(void* p) { Memory::Free(p); }
void operator delete[](void* p) { Memory::Free(p); }
void operator delete(void* p, unsigned int) { Memory::Free(p); }
void operator delete[](void* p, unsigned int) { Memory::Free(p); }
