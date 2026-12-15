#include "types.hpp"
#include "gdt.hpp"
#include "interrupts.hpp"
#include "keyboard.hpp"
#include "port.hpp"

void print(char* s)
{
    static uint16_t* VideoMemory = (uint16_t*)0xb8000;
    static uint8_t x = 0; 
    static uint8_t y = 0;

    for(int i = 0; s[i] != '\0'; ++i)
    {
        switch(s[i])
        {
            case '\n':
                y++;
                x=0;
                break;
            case '\t':
                x+=4;
                break;
            case '\b':
                x = (x==0) ? (0) : (x - 1);
                VideoMemory[80*y+x] = (VideoMemory[80*y+x] & 0xFF00) | '\0';
                break;
            default:
                VideoMemory[80*y+x] = (VideoMemory[80*y+x] & 0xFF00) | s[i];
                x++;
                break;
        }

        if(x >= 80)
        {
            x = 0;
            y++;
        }
        if(y >= 25)
        {
            for(y = 0; y < 25; y++)
                for(x=0; x < 80; x++)
                    VideoMemory[80*y+x] = (VideoMemory[80*y+x] & 0xFF00) | ' ';
            x=0;
            y=0;
        }
    }
}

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

void clearScreen()
{
    uint16_t* VideoMemory = (uint16_t*)0xb8000;
    for(int i = 0; i < 80*25; i++)
        VideoMemory[i] = 0x0700 | ' ';  // light grey on black
}

extern "C" void entry(const void* multiboot_struct, unsigned int magicnumber)
{
    clearScreen();
    print("Hello World!\n");
    print("Type something:\n");
    GlobalDescriptorTable gdt;
    InterruptManager idt(&gdt);
    KeyboardDriver keyboard(&idt);
    idt.Activate();

    while(1)
    {

    }
}