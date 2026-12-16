#ifndef __STATUSBAR_H
#define __STATUSBAR_H

// The blue bar on the top row: OS name, uptime and the time of day.
namespace StatusBar
{
    void Draw();
    void SetTitle(const char* title);
}

#endif
