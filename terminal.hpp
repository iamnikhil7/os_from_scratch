#ifndef __TERMINAL_H
#define __TERMINAL_H
#include "types.hpp"

// VGA text mode driver: 80 x 25 characters at 0xB8000, each one a byte of
// text and a byte of colour (background in the high nibble, text in the low).

enum Color
{
    BLACK = 0, BLUE = 1, GREEN = 2, CYAN = 3, RED = 4, MAGENTA = 5, BROWN = 6,
    LIGHT_GREY = 7, DARK_GREY = 8, LIGHT_BLUE = 9, LIGHT_GREEN = 10,
    LIGHT_CYAN = 11, LIGHT_RED = 12, PINK = 13, YELLOW = 14, WHITE = 15
};

namespace Terminal
{
    const int WIDTH = 80;
    const int HEIGHT = 25;

    // Row 0 is kept for the status bar, so text scrolls inside rows 1 to 24.
    void Init();
    void Clear();
    void SetColor(uint8_t fg, uint8_t bg = BLACK);
    uint8_t GetColor();
    void PutChar(char c);
    void Print(const char* s);
    void PrintColored(const char* s, uint8_t fg);
    void PrintDec(int32_t n);
    void PrintHex(uint32_t n);
    void Backspace();

    // Direct access for full-screen programs and the status bar.
    void WriteAt(int x, int y, char c, uint8_t color);
    void WriteStringAt(int x, int y, const char* s, uint8_t color);
    void FillRow(int y, uint8_t color);
    void SetCursorVisible(bool visible);
    void MoveCursor(int x, int y);
    int CursorX();
    int CursorY();
}

// Kept for older code that just wants to print something.
void print(char* s);

#endif
