#include "types.hpp"
#include "gdt.hpp"
#include "interrupts.hpp"
#include "keyboard.hpp"
#include "port.hpp"
#include "terminal.hpp"
#include "timer.hpp"
#include "memory.hpp"
#include "statusbar.hpp"
#include "shell.hpp"

typedef void (*constructor)();
extern "C" constructor start_ctors;
extern "C" constructor end_ctors;
extern "C" void callConstructors()
{
    for(constructor* i = &start_ctors; i != &end_ctors; i++)
    {
        (*i)();
    }
}

extern "C" void entry(const void* multiboot_struct, unsigned int magicnumber)
{
    Terminal::Init();

    // GRUB (or v86) hands us a multiboot info block. Bytes 8 to 11 hold the
    // amount of memory above 1 MB, in KB. The heap starts at 4 MB, well past
    // the kernel and its 2 MB stack.
    const uint32_t* info = (const uint32_t*)multiboot_struct;
    uint32_t memoryTop = 0x100000 + info[2] * 1024;
    uint32_t heapStart = 0x400000;
    uint32_t heapSize = memoryTop - heapStart;
    if (heapSize > 32 * 1024 * 1024) heapSize = 32 * 1024 * 1024;
    Memory::Init(heapStart, heapSize);

    GlobalDescriptorTable gdt;
    InterruptManager idt(&gdt);
    TimerDriver timer(&idt);
    KeyboardDriver keyboard(&idt);
    StatusBar::Draw();
    Timer::OnSecond(StatusBar::Draw);
    idt.Activate();

    Shell::Run();
}
