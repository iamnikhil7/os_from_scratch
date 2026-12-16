#include "keyboard.hpp"

// Scan code set 1, which is what the PC keyboard controller hands us.
static const char normalMap[0x3A] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    '-', '=', '\b', '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',
    'o', 'p', '[', ']', '\n', 0, 'a', 's', 'd', 'f', 'g', 'h',
    'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
    'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ',
};

static const char shiftMap[0x3A] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')',
    '_', '+', '\b', '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
    'O', 'P', '{', '}', '\n', 0, 'A', 'S', 'D', 'F', 'G', 'H',
    'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' ',
};

static const int BUFFER_SIZE = 64;
static volatile uint8_t buffer[BUFFER_SIZE];
static volatile int head = 0;
static volatile int tail = 0;
static volatile bool ctrlDown = false;

static void Push(uint8_t key)
{
    int next = (head + 1) % BUFFER_SIZE;
    if (next == tail) return;  // full: drop the key rather than overwrite
    buffer[head] = key;
    head = next;
}

namespace Keyboard
{
    bool HasKey() { return head != tail; }

    uint8_t GetKey()
    {
        if (head == tail) return 0;
        uint8_t key = buffer[tail];
        tail = (tail + 1) % BUFFER_SIZE;
        return key;
    }

    void Flush() { tail = head; }
    bool CtrlHeld() { return ctrlDown; }
}

KeyboardDriver::KeyboardDriver(InterruptManager* manager) :
    InterruptHandler(0x21, manager),
    dataport(0x60),
    commandport(0x64),
    shift(false),
    ctrl(false),
    capsLock(false),
    extended(false)
{
    while(commandport.Read() & 0x1)
    {
        dataport.Read();
    }
    commandport.Write(0xAE);  // enable the keyboard
    commandport.Write(0x20);  // read the controller config
    uint8_t status = (dataport.Read() | 1) & ~0x10;
    commandport.Write(0x60);  // write it back with interrupts on
    dataport.Write(status);

    dataport.Write(0xF4);     // start sending scan codes
}

KeyboardDriver::~KeyboardDriver()
{
}

uint32_t KeyboardDriver::HandleInterrupt(uint32_t esp)
{
    uint8_t code = dataport.Read();

    if (code == 0xE0)
    {
        extended = true;
        return esp;
    }

    bool released = code & 0x80;
    uint8_t key = code & 0x7F;
    bool wasExtended = extended;
    extended = false;

    // Modifier keys: remember whether they're held.
    if (key == 0x2A || key == 0x36) { shift = !released; return esp; }
    if (key == 0x1D) { ctrl = !released; ctrlDown = ctrl; return esp; }
    if (key == 0x38) return esp;  // alt, unused
    if (released) return esp;
    if (key == 0x3A) { capsLock = !capsLock; return esp; }

    // Arrow keys and friends (the keypad sends the same codes without 0xE0).
    switch (key)
    {
        case 0x48: Push(KEY_UP); return esp;
        case 0x50: Push(KEY_DOWN); return esp;
        case 0x4B: Push(KEY_LEFT); return esp;
        case 0x4D: Push(KEY_RIGHT); return esp;
        case 0x47: Push(KEY_HOME); return esp;
        case 0x4F: Push(KEY_END); return esp;
        case 0x53: Push(KEY_DELETE); return esp;
        case 0x49: Push(KEY_PAGE_UP); return esp;
        case 0x51: Push(KEY_PAGE_DOWN); return esp;
        case 0x3B: Push(KEY_F1); return esp;
        case 0x3C: Push(KEY_F2); return esp;
        case 0x3D: Push(KEY_F3); return esp;
        case 0x3E: Push(KEY_F4); return esp;
    }
    (void)wasExtended;

    if (key >= 0x3A) return esp;
    char c = shift ? shiftMap[key] : normalMap[key];
    if (!c) return esp;

    // Caps lock flips letters only.
    if (capsLock && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
        c ^= 0x20;

    // Ctrl + letter gives the classic control codes (Ctrl+C is 3, Ctrl+L is 12).
    if (ctrl && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')))
        c = (c | 0x20) - 'a' + 1;

    Push((uint8_t)c);
    return esp;
}
