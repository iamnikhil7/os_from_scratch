#ifndef __CPU_H
#define __CPU_H
#include "types.hpp"

namespace CPU
{
    // Fills vendor (13 bytes) and brand (49 bytes) using the cpuid instruction.
    void Identify(char* vendor, char* brand);
    void Reboot();
    void Halt();
}

#endif
