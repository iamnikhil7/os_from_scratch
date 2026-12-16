#include "statusbar.hpp"
#include "terminal.hpp"
#include "timer.hpp"
#include "rtc.hpp"

static const char* title = "os_from_scratch";
static const uint8_t BAR = WHITE | (BLUE << 4);
static const uint8_t DIM = LIGHT_CYAN | (BLUE << 4);

static void TwoDigits(char* out, uint32_t v)
{
    out[0] = '0' + (v / 10) % 10;
    out[1] = '0' + v % 10;
}

namespace StatusBar
{
    void SetTitle(const char* t)
    {
        title = t;
        Draw();
    }

    void Draw()
    {
        Terminal::FillRow(0, BAR);
        Terminal::WriteStringAt(2, 0, title, BAR);

        uint32_t s = Timer::Seconds();
        char up[] = "up 00:00:00";
        TwoDigits(up + 3, s / 3600);
        TwoDigits(up + 6, (s / 60) % 60);
        TwoDigits(up + 9, s % 60);
        Terminal::WriteStringAt(34, 0, up, DIM);

        DateTime now = RTC::Now();
        char clock[] = "00:00:00";
        TwoDigits(clock, now.hour);
        TwoDigits(clock + 3, now.minute);
        TwoDigits(clock + 6, now.second);
        Terminal::WriteStringAt(Terminal::WIDTH - 10, 0, clock, BAR);
    }
}
