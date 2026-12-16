#include "types.hpp"
#include "gdt.hpp"
#include "interrupts.hpp"
#include "keyboard.hpp"
#include "port.hpp"
#include "terminal.hpp"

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
    Terminal::FillRow(0, WHITE | (BLUE << 4));
    Terminal::WriteStringAt(2, 0, "os_from_scratch", WHITE | (BLUE << 4));
    Terminal::PrintColored("Hello World!\n", LIGHT_GREEN);
    Terminal::Print("Type something:\n");
    GlobalDescriptorTable gdt;
    InterruptManager idt(&gdt);
    KeyboardDriver keyboard(&idt);
    idt.Activate();

    while(1)
    {
        // Echo whatever is typed. Interrupts fill the key buffer; we wait
        // with hlt between keys so the CPU isn't spinning at 100%.
        while (Keyboard::HasKey())
        {
            uint8_t key = Keyboard::GetKey();
            if (key < 0x80)
                Terminal::PutChar((char)key);
        }
        asm volatile("hlt");
    }
}