#include "cpu.hpp"
#include "port.hpp"

static void cpuid(uint32_t leaf, uint32_t* a, uint32_t* b, uint32_t* c, uint32_t* d)
{
    asm volatile("cpuid" : "=a"(*a), "=b"(*b), "=c"(*c), "=d"(*d) : "a"(leaf));
}

static void Copy4(char* dst, uint32_t v)
{
    for (int i = 0; i < 4; i++) dst[i] = (v >> (8 * i)) & 0xFF;
}

namespace CPU
{
    void Identify(char* vendor, char* brand)
    {
        uint32_t a, b, c, d;
        cpuid(0, &a, &b, &c, &d);
        Copy4(vendor, b);
        Copy4(vendor + 4, d);
        Copy4(vendor + 8, c);
        vendor[12] = 0;

        brand[0] = 0;
        cpuid(0x80000000, &a, &b, &c, &d);
        if (a < 0x80000004) return;
        for (uint32_t leaf = 0; leaf < 3; leaf++)
        {
            cpuid(0x80000002 + leaf, &a, &b, &c, &d);
            Copy4(brand + leaf * 16, a);
            Copy4(brand + leaf * 16 + 4, b);
            Copy4(brand + leaf * 16 + 8, c);
            Copy4(brand + leaf * 16 + 12, d);
        }
        brand[48] = 0;
        // Brand strings are often padded with leading spaces.
        int start = 0;
        while (brand[start] == ' ') start++;
        if (start)
        {
            int i = 0;
            while ((brand[i] = brand[i + start])) i++;
        }
    }

    void Reboot()
    {
        // Ask the keyboard controller to pulse the CPU reset line.
        Port8Bit command(0x64);
        asm volatile("cli");
        while (command.Read() & 0x02) {}
        command.Write(0xFE);
        Halt();
    }

    void Halt()
    {
        asm volatile("cli");
        while (1) asm volatile("hlt");
    }
}
