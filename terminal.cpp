#include "terminal.hpp"
#include "port.hpp"

static uint16_t* const VideoMemory = (uint16_t*)0xb8000;
static int cursorX = 0;
static int cursorY = 1;
static uint8_t color = LIGHT_GREY | (BLACK << 4);
static const int TOP = 1;  // first row text may use

static Port8Bit crtIndex(0x3D4);
static Port8Bit crtData(0x3D5);

static inline uint16_t Cell(char c, uint8_t col)
{
    return (uint16_t)(uint8_t)c | ((uint16_t)col << 8);
}

static void UpdateHardwareCursor()
{
    uint16_t pos = cursorY * Terminal::WIDTH + cursorX;
    crtIndex.Write(0x0F);
    crtData.Write(pos & 0xFF);
    crtIndex.Write(0x0E);
    crtData.Write((pos >> 8) & 0xFF);
}

static void Scroll()
{
    // Move every line up by one and blank the last line.
    for (int y = TOP; y < Terminal::HEIGHT - 1; y++)
        for (int x = 0; x < Terminal::WIDTH; x++)
            VideoMemory[y * Terminal::WIDTH + x] = VideoMemory[(y + 1) * Terminal::WIDTH + x];
    for (int x = 0; x < Terminal::WIDTH; x++)
        VideoMemory[(Terminal::HEIGHT - 1) * Terminal::WIDTH + x] = Cell(' ', color);
    cursorY = Terminal::HEIGHT - 1;
}

namespace Terminal
{
    void Init()
    {
        SetCursorVisible(true);
        Clear();
    }

    void Clear()
    {
        for (int y = TOP; y < HEIGHT; y++)
            for (int x = 0; x < WIDTH; x++)
                VideoMemory[y * WIDTH + x] = Cell(' ', color);
        cursorX = 0;
        cursorY = TOP;
        UpdateHardwareCursor();
    }

    void SetColor(uint8_t fg, uint8_t bg) { color = (fg & 0x0F) | ((bg & 0x0F) << 4); }
    uint8_t GetColor() { return color; }

    void PutChar(char c)
    {
        switch (c)
        {
            case '\n':
                cursorX = 0;
                cursorY++;
                break;
            case '\t':
                cursorX = (cursorX + 4) & ~3;
                break;
            case '\b':
                Backspace();
                return;
            default:
                VideoMemory[cursorY * WIDTH + cursorX] = Cell(c, color);
                cursorX++;
                break;
        }
        if (cursorX >= WIDTH)
        {
            cursorX = 0;
            cursorY++;
        }
        if (cursorY >= HEIGHT)
            Scroll();
        UpdateHardwareCursor();
    }

    void Backspace()
    {
        if (cursorX > 0)
            cursorX--;
        else if (cursorY > TOP)
        {
            cursorY--;
            cursorX = WIDTH - 1;
        }
        VideoMemory[cursorY * WIDTH + cursorX] = Cell(' ', color);
        UpdateHardwareCursor();
    }

    void Print(const char* s)
    {
        for (int i = 0; s[i]; i++)
            PutChar(s[i]);
    }

    void PrintColored(const char* s, uint8_t fg)
    {
        uint8_t saved = color;
        color = (color & 0xF0) | (fg & 0x0F);
        Print(s);
        color = saved;
    }

    void PrintDec(int32_t n)
    {
        char buf[12];
        int i = 0;
        bool negative = n < 0;
        uint32_t v = negative ? (uint32_t)(-n) : (uint32_t)n;
        do { buf[i++] = '0' + v % 10; v /= 10; } while (v);
        if (negative) PutChar('-');
        while (i) PutChar(buf[--i]);
    }

    void PrintHex(uint32_t n)
    {
        const char* hex = "0123456789ABCDEF";
        Print("0x");
        for (int shift = 28; shift >= 0; shift -= 4)
            PutChar(hex[(n >> shift) & 0xF]);
    }

    void WriteAt(int x, int y, char c, uint8_t col)
    {
        if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) return;
        VideoMemory[y * WIDTH + x] = Cell(c, col);
    }

    void WriteStringAt(int x, int y, const char* s, uint8_t col)
    {
        for (int i = 0; s[i] && x + i < WIDTH; i++)
            WriteAt(x + i, y, s[i], col);
    }

    void FillRow(int y, uint8_t col)
    {
        for (int x = 0; x < WIDTH; x++)
            WriteAt(x, y, ' ', col);
    }

    void SetCursorVisible(bool visible)
    {
        crtIndex.Write(0x0A);
        crtData.Write(visible ? 0x0D : 0x20);  // bit 5 hides the cursor
        if (visible)
        {
            crtIndex.Write(0x0B);
            crtData.Write(0x0F);
        }
    }

    void MoveCursor(int x, int y)
    {
        cursorX = x;
        cursorY = y;
        UpdateHardwareCursor();
    }

    int CursorX() { return cursorX; }
    int CursorY() { return cursorY; }
}

void print(char* s)
{
    Terminal::Print(s);
}
