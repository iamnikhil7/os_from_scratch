#include "lib.hpp"

uint32_t strlen(const char* s)
{
    uint32_t n = 0;
    while (s[n]) n++;
    return n;
}

int strcmp(const char* a, const char* b)
{
    while (*a && *a == *b) { a++; b++; }
    return (uint8_t)*a - (uint8_t)*b;
}

int strncmp(const char* a, const char* b, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++)
    {
        if (a[i] != b[i] || !a[i]) return (uint8_t)a[i] - (uint8_t)b[i];
    }
    return 0;
}

void strcpy(char* dst, const char* src)
{
    while ((*dst++ = *src++)) {}
}

void* memset(void* dst, int value, uint32_t n)
{
    uint8_t* d = (uint8_t*)dst;
    for (uint32_t i = 0; i < n; i++) d[i] = (uint8_t)value;
    return dst;
}

void* memcpy(void* dst, const void* src, uint32_t n)
{
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (uint32_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

bool isdigit(char c) { return c >= '0' && c <= '9'; }
bool isspace(char c) { return c == ' ' || c == '\t' || c == '\n'; }
char tolower(char c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }

int32_t atoi(const char* s, bool* ok)
{
    int32_t sign = 1, value = 0;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') { s++; }
    if (!*s) { if (ok) *ok = false; return 0; }
    while (*s)
    {
        if (!isdigit(*s)) { if (ok) *ok = false; return 0; }
        value = value * 10 + (*s - '0');
        s++;
    }
    if (ok) *ok = true;
    return sign * value;
}

char* utoa(uint32_t n, char* buf, int base)
{
    const char* digits = "0123456789ABCDEF";
    char tmp[33];
    int i = 0;
    do { tmp[i++] = digits[n % base]; n /= base; } while (n);
    int j = 0;
    while (i) buf[j++] = tmp[--i];
    buf[j] = 0;
    return buf;
}

char* itoa(int32_t n, char* buf, int base)
{
    if (n < 0 && base == 10)
    {
        buf[0] = '-';
        utoa((uint32_t)(-n), buf + 1, base);
        return buf;
    }
    return utoa((uint32_t)n, buf, base);
}
