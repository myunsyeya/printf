/* Internal header for parsing printf format strings.
   Simplified version following glibc structure.  */

#ifndef PRINTF_PARSE_H
#define PRINTF_PARSE_H

#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <stdbool.h>

/* Flag characters */
#define FLAG_MINUS    (1 << 0)  /* - (left justify) */
#define FLAG_PLUS     (1 << 1)  /* + (always show sign) */
#define FLAG_SPACE    (1 << 2)  /*   (space for positive) */
#define FLAG_HASH     (1 << 3)  /* # (alternate form) */
#define FLAG_ZERO     (1 << 4)  /* 0 (zero pad) */
#define FLAG_QUOTE    (1 << 5)  /* ' (grouping) */

/* Length modifiers */
enum {
    LENGTH_NONE = 0,
    LENGTH_hh,    /* char */
    LENGTH_h,     /* short */
    LENGTH_l,     /* long */
    LENGTH_ll,    /* long long */
    LENGTH_j,     /* intmax_t */
    LENGTH_z,     /* size_t */
    LENGTH_t,     /* ptrdiff_t */
    LENGTH_L      /* long double */
};

/* Printf info structure (parsed format specification) */
struct printf_info {
    int prec;              /* Precision, or -1 if not specified */
    int width;             /* Width, or -1 if not specified */
    unsigned int flags;    /* Flag characters */
    char spec;             /* Conversion specifier */
    char pad;              /* Padding character (' ' or '0') */
    char length_modifier;  /* Length modifier (LENGTH_*) */
};

/* Printf spec structure (full specification with positions) */
struct printf_spec {
    struct printf_info info;

    /* Pointers into format string */
    const UCHAR_T *end_of_fmt;
    const UCHAR_T *next_fmt;

    /* Argument positions (-1 if not using positional args) */
    int prec_arg;
    int width_arg;
    int data_arg;
};

/* Read a simple integer from a string and update the string pointer.
   Assumes the first character is a digit.
   Returns -1 on overflow.  */
static inline int
read_int(const UCHAR_T **pstr)
{
    int retval = **pstr - L_('0');

    while (ISDIGIT(*++(*pstr))) {
        if (retval >= 0) {
            /* Check for overflow */
            if (INT_MAX / 10 < retval) {
                retval = -1;
            } else {
                int digit = **pstr - L_('0');
                retval *= 10;
                if (INT_MAX - digit < retval) {
                    retval = -1;
                } else {
                    retval += digit;
                }
            }
        }
    }

    return retval;
}

/* Find the next '%' or end of string */
static inline const UCHAR_T *
find_spec(const UCHAR_T *format)
{
    while (*format != L_('\0') && *format != L_('%')) {
        format++;
    }
    return format;
}

/* Parse one format specification.
   FORMAT must point to a '%' character.
   Fills in SPEC with the parsed details.
   Returns 0 on success, -1 on error.  */
static int
parse_one_spec(const UCHAR_T *format, struct printf_spec *spec)
{
    const UCHAR_T *fmt = format;

    /* Initialize spec */
    spec->info.flags = 0;
    spec->info.width = -1;
    spec->info.prec = -1;
    spec->info.length_modifier = LENGTH_NONE;
    spec->info.pad = L_(' ');
    spec->width_arg = -1;
    spec->prec_arg = -1;

    /* Skip '%' */
    fmt++;

    /* Parse flags */
    bool done = false;
    while (!done) {
        switch (*fmt) {
            case L_('-'):
                spec->info.flags |= FLAG_MINUS;
                fmt++;
                break;
            case L_('+'):
                spec->info.flags |= FLAG_PLUS;
                fmt++;
                break;
            case L_(' '):
                spec->info.flags |= FLAG_SPACE;
                fmt++;
                break;
            case L_('#'):
                spec->info.flags |= FLAG_HASH;
                fmt++;
                break;
            case L_('0'):
                spec->info.flags |= FLAG_ZERO;
                fmt++;
                break;
            case L_('\''):
                spec->info.flags |= FLAG_QUOTE;
                fmt++;
                break;
            default:
                done = true;
                break;
        }
    }

    /* Parse width */
    if (ISDIGIT(*fmt)) {
        spec->info.width = read_int(&fmt);
    } else if (*fmt == L_('*')) {
        spec->width_arg = 0;  /* Will be handled by caller */
        fmt++;
    }

    /* Parse precision */
    if (*fmt == L_('.')) {
        fmt++;
        if (ISDIGIT(*fmt)) {
            spec->info.prec = read_int(&fmt);
        } else if (*fmt == L_('*')) {
            spec->prec_arg = 0;  /* Will be handled by caller */
            fmt++;
        } else {
            spec->info.prec = 0;
        }
    }

    /* Parse length modifier */
    switch (*fmt) {
        case L_('h'):
            if (fmt[1] == L_('h')) {
                spec->info.length_modifier = LENGTH_hh;
                fmt += 2;
            } else {
                spec->info.length_modifier = LENGTH_h;
                fmt++;
            }
            break;
        case L_('l'):
            if (fmt[1] == L_('l')) {
                spec->info.length_modifier = LENGTH_ll;
                fmt += 2;
            } else {
                spec->info.length_modifier = LENGTH_l;
                fmt++;
            }
            break;
        case L_('j'):
            spec->info.length_modifier = LENGTH_j;
            fmt++;
            break;
        case L_('z'):
            spec->info.length_modifier = LENGTH_z;
            fmt++;
            break;
        case L_('t'):
            spec->info.length_modifier = LENGTH_t;
            fmt++;
            break;
        case L_('L'):
            spec->info.length_modifier = LENGTH_L;
            fmt++;
            break;
    }

    /* Parse conversion specifier */
    spec->info.spec = *fmt;

    /* Validate specifier */
    switch (*fmt) {
        case L_('d'): case L_('i'): case L_('o'): case L_('u'):
        case L_('x'): case L_('X'): case L_('f'): case L_('F'):
        case L_('e'): case L_('E'): case L_('g'): case L_('G'):
        case L_('a'): case L_('A'): case L_('c'): case L_('s'):
        case L_('p'): case L_('n'): case L_('%'):
            fmt++;
            break;
        default:
            return -1;  /* Invalid specifier */
    }

    /* Adjust padding based on flags */
    if (spec->info.flags & FLAG_MINUS) {
        /* Left justify - no zero padding */
        spec->info.flags &= ~FLAG_ZERO;
    }

    if (spec->info.flags & FLAG_ZERO) {
        spec->info.pad = L_('0');
    }

    /* + flag overrides space flag */
    if (spec->info.flags & FLAG_PLUS) {
        spec->info.flags &= ~FLAG_SPACE;
    }

    spec->end_of_fmt = fmt;
    spec->next_fmt = fmt;

    return 0;
}

#endif /* PRINTF_PARSE_H */