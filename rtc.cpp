#include "rtc.hpp"
#include "port.hpp"

static uint8_t ReadRegister(uint8_t reg)
{
    Port8Bit index(0x70);
    Port8Bit data(0x71);
    index.Write(reg);
    return data.Read();
}

static bool UpdateInProgress()
{
    return ReadRegister(0x0A) & 0x80;
}

static uint8_t FromBCD(uint8_t v)
{
    return (v & 0x0F) + ((v >> 4) * 10);
}

namespace RTC
{
    DateTime Now()
    {
        // Don't read while the chip is in the middle of ticking over.
        while (UpdateInProgress()) {}

        DateTime t;
        t.second = ReadRegister(0x00);
        t.minute = ReadRegister(0x02);
        t.hour = ReadRegister(0x04);
        t.day = ReadRegister(0x07);
        t.month = ReadRegister(0x08);
        uint8_t year = ReadRegister(0x09);
        uint8_t statusB = ReadRegister(0x0B);

        // Most machines store the values as BCD unless bit 2 says otherwise.
        if (!(statusB & 0x04))
        {
            t.second = FromBCD(t.second);
            t.minute = FromBCD(t.minute);
            t.hour = FromBCD(t.hour & 0x7F) | (t.hour & 0x80);
            t.day = FromBCD(t.day);
            t.month = FromBCD(t.month);
            year = FromBCD(year);
        }
        // 12 hour clock: the top bit means PM.
        if (!(statusB & 0x02) && (t.hour & 0x80))
            t.hour = ((t.hour & 0x7F) + 12) % 24;

        t.year = 2000 + year;
        return t;
    }
}
