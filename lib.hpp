#ifndef __LIB_H
#define __LIB_H
#include "types.hpp"

// The small bits of the C library the kernel needs. There is no libc here,
// so these are written by hand.

uint32_t strlen(const char* s);
int strcmp(const char* a, const char* b);
int strncmp(const char* a, const char* b, uint32_t n);
void strcpy(char* dst, const char* src);
void* memset(void* dst, int value, uint32_t n);
void* memcpy(void* dst, const void* src, uint32_t n);
bool isdigit(char c);
bool isspace(char c);
char tolower(char c);

// Parse a signed decimal number. Sets ok to false if s is not a number.
int32_t atoi(const char* s, bool* ok = 0);

// Write n into buf in the given base (2 to 16). Returns buf.
char* itoa(int32_t n, char* buf, int base = 10);
char* utoa(uint32_t n, char* buf, int base = 10);

#endif
