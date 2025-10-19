/* vfprintf internal implementation.
   Following glibc structure.  */

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <limits.h>

/* Include buffer implementation */
#include "printf_buffer-char.h"

/* Include parsing utilities */
#include "printf-parse.h"

/* Include integer conversion */
#include "_itoa.h"

/* Define LABEL macro for goto-based dispatch (like glibc) */
#define LABEL(name) name

/* Macros to extract arguments from va_list */
#define process_arg_int() \
    va_arg(ap, int)

#define process_arg_unsigned_int() \
    va_arg(ap, unsigned int)

#define process_arg_long_int() \
    va_arg(ap, long int)

#define process_arg_unsigned_long_int() \
    va_arg(ap, unsigned long int)

#define process_arg_long_long_int() \
    va_arg(ap, long long int)

#define process_arg_unsigned_long_long_int() \
    va_arg(ap, unsigned long long int)

#define process_arg_string() \
    va_arg(ap, char *)

#define process_arg_pointer() \
    va_arg(ap, void *)

#define process_arg_int_ptr() \
    va_arg(ap, int *)

#define process_arg_char_ptr() \
    va_arg(ap, signed char *)

#define process_arg_short_int_ptr() \
    va_arg(ap, short int *)

#define process_arg_long_int_ptr() \
    va_arg(ap, long int *)

#define process_arg_long_long_int_ptr() \
    va_arg(ap, long long int *)

/* Main vfprintf implementation */
int
__vfprintf_internal(FILE *s, const char *format, va_list ap)
{
    /* Buffer for output (following glibc size) */
    char output_buffer[PRINTF_BUFFER_SIZE];
    struct Xprintf_buffer buf_impl;
    struct Xprintf_buffer *buf = &buf_impl;

    /* Initialize buffer with FILE* for auto-flush */
    Xprintf_buffer_init(buf, output_buffer, sizeof(output_buffer), s);

    /* Format parsing state */
    const UCHAR_T *fmt = (const UCHAR_T *)format;

    /* Process format string */
    while (*fmt != L_('\0')) {
        /* Find next format specifier */
        const UCHAR_T *spec_start = find_spec(fmt);

        /* Output literal characters before specifier */
        if (spec_start > fmt) {
            Xprintf_buffer_puts(buf, (const char *)fmt, spec_start - fmt);
            fmt = spec_start;
        }

        /* Check if we're at end */
        if (*fmt == L_('\0')) {
            break;
        }

        /* Parse format specification */
        struct printf_spec spec;
        if (parse_one_spec(fmt, &spec) < 0) {
            /* Invalid format - just output the '%' and continue */
            Xprintf_buffer_putc(buf, L_('%'));
            fmt++;
            continue;
        }

        /* Extract format information */
        int width = spec.info.width;
        int prec = spec.info.prec;
        unsigned int flags = spec.info.flags;
        char pad = spec.info.pad;
        CHAR_T spec_char = spec.info.spec;

        /* Handle width from argument */
        if (spec.width_arg >= 0) {
            width = va_arg(ap, int);
            if (width < 0) {
                width = -width;
                flags |= FLAG_MINUS;
            }
        }

        /* Handle precision from argument */
        if (spec.prec_arg >= 0) {
            prec = va_arg(ap, int);
            if (prec < 0) {
                prec = -1;
            }
        }

        /* Determine conversion properties */
        bool is_short = (spec.info.length_modifier == LENGTH_h);
        bool is_long_num = (spec.info.length_modifier == LENGTH_l);
        bool is_longlong = (spec.info.length_modifier == LENGTH_ll);
        bool is_char = (spec.info.length_modifier == LENGTH_hh);

        bool alt = (flags & FLAG_HASH) != 0;
        bool space = (flags & FLAG_SPACE) != 0;
        bool left = (flags & FLAG_MINUS) != 0;
        bool showsign = (flags & FLAG_PLUS) != 0;

        /* Work buffer for number conversion */
        char workbuf[256];
        char *workend = workbuf + sizeof(workbuf);
        char *string;
        size_t len;

        int base = 10;
        bool is_negative = false;

        /* Union for number values */
        union {
            unsigned long long longlong;
            unsigned long word;
        } number;

        /* Dispatch based on conversion specifier (using goto like glibc) */
        if (spec_char == L_('%'))
            goto form_percent;
        else if (spec_char == L_('d') || spec_char == L_('i'))
            goto form_integer;
        else if (spec_char == L_('u'))
            goto form_unsigned;
        else if (spec_char == L_('o'))
            goto form_octal;
        else if (spec_char == L_('x') || spec_char == L_('X'))
            goto form_hexa;
        else if (spec_char == L_('c'))
            goto form_character;
        else if (spec_char == L_('s'))
            goto form_string;
        else if (spec_char == L_('p'))
            goto form_pointer;
        else if (spec_char == L_('n'))
            goto form_number;
        else
            goto form_unknown;

        /* Include argument processing (like glibc includes vfprintf-process-arg.c) */
        #include "vfprintf-process-arg.c"

    cont:
        /* Move to next format spec */
        fmt = spec.end_of_fmt;
    }

    /* Final flush and error check (glibc style done() function)
       - Flushes remaining data
       - Returns -1 on error, or written count on success
       - This is where errors are finally reported after all va_args consumed */
    return Xprintf_buffer_done(buf);
}