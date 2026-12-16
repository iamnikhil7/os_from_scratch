#ifndef __KEYBOARD__H
#define __KEYBOARD__H
#include "interrupts.hpp"

// Special keys come out of the buffer as codes above 0x80 so they never
// clash with normal characters.
enum SpecialKey
{
    KEY_ESC = 27,
    KEY_UP = 0x80, KEY_DOWN, KEY_LEFT, KEY_RIGHT,
    KEY_HOME, KEY_END, KEY_DELETE, KEY_PAGE_UP, KEY_PAGE_DOWN,
    KEY_F1, KEY_F2, KEY_F3, KEY_F4
};

struct KeyboardDriver : public InterruptHandler
{
    KeyboardDriver(InterruptManager* manager);
    ~KeyboardDriver();
    virtual uint32_t HandleInterrupt(uint32_t esp);

    private:
        Port8Bit dataport;
        Port8Bit commandport;
        bool shift;
        bool ctrl;
        bool capsLock;
        bool extended;
};

// The interrupt handler only decodes keys and drops them into a small ring
// buffer. Whoever is running (the shell, a game) reads from it when ready.
namespace Keyboard
{
    bool HasKey();
    uint8_t GetKey();      // 0 if nothing is waiting
    void Flush();
    bool CtrlHeld();
}

#endif // __KEYBOARD_H
