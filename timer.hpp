#ifndef __TIMER_H
#define __TIMER_H
#include "interrupts.hpp"

// Programmable interval timer (PIT), channel 0, wired to IRQ 0.
// It fires TICKS_PER_SECOND times a second and that's our sense of time.

const uint32_t TICKS_PER_SECOND = 100;

struct TimerDriver : public InterruptHandler
{
    TimerDriver(InterruptManager* manager);
    virtual uint32_t HandleInterrupt(uint32_t esp);
};

namespace Timer
{
    uint32_t Ticks();
    uint32_t Seconds();
    void Sleep(uint32_t milliseconds);

    // Called once a second from the timer interrupt (used by the status bar).
    void OnSecond(void (*callback)());
}

#endif
