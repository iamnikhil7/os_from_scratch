#ifndef __RTC_H
#define __RTC_H
#include "types.hpp"

// The real-time clock in the CMOS chip: the date and time the BIOS keeps.
struct DateTime
{
    uint8_t second, minute, hour, day, month;
    uint16_t year;
};

namespace RTC
{
    DateTime Now();
}

#endif
