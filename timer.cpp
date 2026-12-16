#include "timer.hpp"

static volatile uint32_t ticks = 0;
static void (*secondCallback)() = 0;

TimerDriver::TimerDriver(InterruptManager* manager) :
    InterruptHandler(0x20, manager)
{
    // The PIT runs at 1,193,182 Hz. Divide it down to TICKS_PER_SECOND.
    uint32_t divisor = 1193182 / TICKS_PER_SECOND;
    Port8Bit command(0x43);
    Port8Bit channel0(0x40);
    command.Write(0x36);  // channel 0, low then high byte, square wave
    channel0.Write(divisor & 0xFF);
    channel0.Write((divisor >> 8) & 0xFF);
}

uint32_t TimerDriver::HandleInterrupt(uint32_t esp)
{
    ticks++;
    if (ticks % TICKS_PER_SECOND == 0 && secondCallback)
        secondCallback();
    return esp;
}

namespace Timer
{
    uint32_t Ticks() { return ticks; }
    uint32_t Seconds() { return ticks / TICKS_PER_SECOND; }

    void Sleep(uint32_t milliseconds)
    {
        uint32_t wait = milliseconds * TICKS_PER_SECOND / 1000;
        if (wait == 0) wait = 1;
        uint32_t target = ticks + wait;
        while (ticks < target)
            asm volatile("hlt");  // sleep until the next interrupt
    }

    void OnSecond(void (*callback)()) { secondCallback = callback; }
}
