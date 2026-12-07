/*
 * libc.c - the small part of the C library that Doom8088 uses, without an
 * operating system: strings, a printf that writes to UART1, and a read-only
 * stdio whose only file is the WAD already loaded in memory.
 *
 * Copyright (C) 2026 DANA-doom. GPLv3 or later (see COPYING).
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "dana.h"
#include "hw.h"

extern uint32_t dana_wad_size;

/* ---- Strings */

void *memmove(void *d, const void *s, size_t n)
{
    uint8_t *dp = d;
    const uint8_t *sp = s;
    if (dp < sp)
        while (n--) *dp++ = *sp++;
    else {
        dp += n; sp += n;
        while (n--) *--dp = *--sp;
    }
    return d;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const uint8_t *p = a, *q = b;
    for (; n; n--, p++, q++)
        if (*p != *q) return *p - *q;
    return 0;
}

void *memchr(const void *s, int c, size_t n)
{
    const uint8_t *p = s;
    for (; n; n--, p++)
        if (*p == (uint8_t)c) return (void *)p;
    return NULL;
}

size_t strlen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return p - s;
}

char *strcpy(char *d, const char *s)
{
    char *r = d;
    while ((*d++ = *s++))
        ;
    return r;
}

char *strncpy(char *d, const char *s, size_t n)
{
    char *r = d;
    for (; n && *s; n--) *d++ = *s++;
    for (; n; n--) *d++ = 0;
    return r;
}

char *strcat(char *d, const char *s)
{
    strcpy(d + strlen(d), s);
    return d;
}

int strcmp(const char *a, const char *b)
{
    for (; *a && *a == *b; a++, b++)
        ;
    return (uint8_t)*a - (uint8_t)*b;
}

int strncmp(const char *a, const char *b, size_t n)
{
    for (; n && *a && *a == *b; n--, a++, b++)
        ;
    return n ? (uint8_t)*a - (uint8_t)*b : 0;
}

int toupper(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
int tolower(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }

int strcasecmp(const char *a, const char *b)
{
    for (; *a && toupper(*a) == toupper(*b); a++, b++)
        ;
    return toupper((uint8_t)*a) - toupper((uint8_t)*b);
}

int strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n && *a && toupper(*a) == toupper(*b); n--, a++, b++)
        ;
    return n ? toupper((uint8_t)*a) - toupper((uint8_t)*b) : 0;
}

int stricmp(const char *a, const char *b) { return strcasecmp(a, b); }

int abs(int x) { return x < 0 ? -x : x; }
long labs(long x) { return x < 0 ? -x : x; }

int atoi(const char *s)
{
    int v = 0, neg = 0;
    while (*s == ' ') s++;
    if (*s == '-') { neg = 1; s++; }
    while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0');
    return neg ? -v : v;
}

/* ---- printf: %d %i %u %x %X %p %s %c %%, flags 0 and -, width, .precision, l. */

static void out(char **p, char *end, char c)
{
    if (*p < end) **p = c;
    (*p)++;
}

int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap)
{
    char *p = buf, *end = buf + (n ? n - 1 : 0);
    for (; *fmt; fmt++) {
        char tmp[12];
        int width = 0, prec = -1, zero = 0, left = 0, len = 0, neg = 0, i;
        unsigned long v;
        const char *s;
        if (*fmt != '%') { out(&p, end, *fmt); continue; }
        fmt++;
        for (;; fmt++) {
            if (*fmt == '0') zero = 1;
            else if (*fmt == '-') left = 1;
            else break;
        }
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        if (*fmt == '.') {
            prec = 0;
            fmt++;
            while (*fmt >= '0' && *fmt <= '9') prec = prec * 10 + (*fmt++ - '0');
        }
        while (*fmt == 'l' || *fmt == 'h') fmt++;
        switch (*fmt) {
        case 'd': case 'i': {
            long sv = va_arg(ap, long);
            neg = sv < 0;
            v = neg ? -(unsigned long)sv : (unsigned long)sv;
            do { tmp[len++] = '0' + v % 10; v /= 10; } while (v);
            s = NULL;
            break;
        }
        case 'u':
            v = va_arg(ap, unsigned long);
            do { tmp[len++] = '0' + v % 10; v /= 10; } while (v);
            s = NULL;
            break;
        case 'x': case 'X': case 'p':
            v = va_arg(ap, unsigned long);
            do { tmp[len++] = "0123456789abcdef"[v & 15] - ((*fmt == 'X' && (v & 15) > 9) ? 32 : 0); v >>= 4; } while (v);
            s = NULL;
            break;
        case 'c':
            tmp[0] = (char)va_arg(ap, int);
            len = 1;
            s = NULL;
            break;
        case 's':
            s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            for (len = 0; s[len] && (prec < 0 || len < prec); len++)
                ;
            break;
        case '%':
            out(&p, end, '%');
            continue;
        default:
            continue;
        }
        if (!left)
            for (i = len + neg; i < width; i++) out(&p, end, zero && !s ? '0' : ' ');
        if (neg) out(&p, end, '-');
        if (s) for (i = 0; i < len; i++) out(&p, end, s[i]);
        else   for (i = len - 1; i >= 0; i--) out(&p, end, tmp[i]);
        if (left)
            for (i = len + neg; i < width; i++) out(&p, end, ' ');
    }
    if (n) *(p < end ? p : end) = 0;
    return p - buf;
}

int vsprintf(char *buf, const char *fmt, va_list ap) { return vsnprintf(buf, 256, fmt, ap); }

int sprintf(char *buf, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(buf, 256, fmt, ap);
    va_end(ap);
    return r;
}

int snprintf(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vsnprintf(buf, n, fmt, ap);
    va_end(ap);
    return r;
}

int vprintf(const char *fmt, va_list ap)
{
    char buf[160];
    int r = vsnprintf(buf, sizeof buf, fmt, ap);
    uart_puts(buf);
    return r;
}

int printf(const char *fmt, ...)
{
    va_list ap;
    int r;
    va_start(ap, fmt);
    r = vprintf(fmt, ap);
    va_end(ap);
    return r;
}

int puts(const char *s)
{
    uart_puts(s);
    uart_puts("\r\n");
    return 0;
}

int putchar(int c)
{
    char s[2] = {(char)c, 0};
    uart_puts(s);
    return c;
}

/* ---- stdio: one read-only file, the WAD at WAD_START. */

static int wadfile;  /* the FILE pointer only has to be non-NULL */
static uint32_t wadpos;

FILE *fopen(const char *name, const char *mode)
{
    (void)name; (void)mode;
    if (!dana_wad_size) return NULL;
    wadpos = 0;
    return (FILE *)&wadfile;
}

int fclose(FILE *f) { (void)f; return 0; }

int fseek(FILE *f, long off, int whence)
{
    (void)f;
    if (whence == SEEK_SET) wadpos = off;
    else if (whence == SEEK_CUR) wadpos += off;
    else wadpos = dana_wad_size + off;
    return 0;
}

long ftell(FILE *f) { (void)f; return wadpos; }

size_t fread(void *ptr, size_t size, size_t n, FILE *f)
{
    uint32_t bytes = size * n;
    (void)f;
    if (wadpos >= dana_wad_size) return 0;
    if (bytes > dana_wad_size - wadpos) bytes = dana_wad_size - wadpos;
    memcpy(ptr, (const uint8_t *)WAD_START + wadpos, bytes);
    wadpos += bytes;
    return size ? bytes / size : 0;
}
