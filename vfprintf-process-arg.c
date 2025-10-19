/* Argument-processing fragment for vfprintf.
   This file is included from vfprintf-internal.c.
   Following glibc structure.  */

/* This file must be included with the following macros defined:
   - LABEL(name): Creates a label for goto-based dispatch
   - process_arg_*: Macros to extract arguments from va_list
   - All variables from vfprintf-internal.c context
*/

{
    /* Process format specification and output */

    LABEL(form_percent) : /* Write a literal "%" */
                          Xprintf_buffer_putc(buf, L_('%'));
    goto cont;

    LABEL(form_integer) : /* Signed decimal integer (d, i) */
                          base = 10;

    if (is_longlong)
    {
        long long int signed_number = process_arg_long_long_int();
        is_negative = signed_number < 0;
        number.longlong = is_negative ? (-signed_number) : signed_number;
        goto LABEL(longlong_number);
    }
    else
    {
        long int signed_number;
        if (is_long_num)
        {
            signed_number = process_arg_long_int();
        }
        else if (is_char)
        {
            signed_number = (signed char)process_arg_int();
        }
        else if (!is_short)
        {
            signed_number = process_arg_int();
        }
        else
        {
            signed_number = (short int)process_arg_int();
        }

        is_negative = signed_number < 0;
        number.word = is_negative ? (-signed_number) : signed_number;
        goto LABEL(number);
    }

    LABEL(form_unsigned) : /* Unsigned decimal integer (u) */
                           base = 10;
    goto LABEL(unsigned_number);

    LABEL(form_octal) : /* Unsigned octal integer (o) */
                        base = 8;
    goto LABEL(unsigned_number);

    LABEL(form_hexa) : /* Unsigned hexadecimal integer (x, X) */
                       base = 16;
    goto LABEL(unsigned_number);

    LABEL(unsigned_number) : /* Unsigned number of base BASE */
                             is_negative = 0;
    showsign = 0;
    space = 0;

    if (is_longlong)
    {
        number.longlong = process_arg_unsigned_long_long_int();

        LABEL(longlong_number) : if (prec < 0)
        {
            prec = 1;
        }
        else
        {
            /* Precision given - ignore '0' flag */
            pad = L_(' ');
        }

        /* If precision is 0 and number is 0, output nothing (except for octal with #) */
        if (prec == 0 && number.longlong == 0)
        {
            string = workend;
            if (base == 8 && alt)
            {
                *--string = L_('0');
            }
        }
        else
        {
            /* Convert number to string */
            string = _itoa(number.longlong, workend, base,
                           spec_char == L_('X') ? 1 : 0);
        }

        /* Simplify test for num != 0 */
        number.word = number.longlong != 0;
    }
    else
    {
        if (is_long_num)
        {
            number.word = process_arg_unsigned_long_int();
        }
        else if (is_char)
        {
            number.word = (unsigned char)process_arg_unsigned_int();
        }
        else if (!is_short)
        {
            number.word = process_arg_unsigned_int();
        }
        else
        {
            number.word = (unsigned short int)process_arg_unsigned_int();
        }

        LABEL(number) : if (prec < 0)
        {
            prec = 1;
        }
        else
        {
            /* Precision given - ignore '0' flag */
            pad = L_(' ');
        }

        /* If precision is 0 and number is 0, output nothing (except for octal with #) */
        if (prec == 0 && number.word == 0)
        {
            string = workend;
            if (base == 8 && alt)
            {
                *--string = L_('0');
            }
        }
        else
        {
            /* Convert number to string */
            string = _itoa_word(number.word, workend, base,
                                spec_char == L_('X') ? 1 : 0);
        }
    }

    /* Calculate string length */
    if (prec >= 0)
    {
        /* Add leading zeros to meet precision */
        size_t numlen = workend - string;
        if ((size_t)prec > numlen)
        {
            size_t diff = prec - numlen;
            while (diff-- > 0)
            {
                *--string = L_('0');
            }
        }
    }

    /* Add prefix for alternate form */
    if (number.word != 0 && alt)
    {
        if (base == 16)
        {
            *--string = spec_char; /* 'x' or 'X' */
            *--string = L_('0');
        }
        else if (base == 8 && string[0] != L_('0'))
        {
            *--string = L_('0');
        }
    }

    /* Add sign or space */
    if (is_negative)
    {
        *--string = L_('-');
    }
    else if (showsign)
    {
        *--string = L_('+');
    }
    else if (space)
    {
        *--string = L_(' ');
    }

    /* Calculate final length */
    len = workend - string;

    /* Output with padding */
    if (width >= 0 && (size_t)width > len)
    {
        size_t padlen = width - len;
        if (pad == L_('0') && (is_negative || showsign || space))
        {
            /* Put sign first, then zeros */
            Xprintf_buffer_putc(buf, *string++);
            len--;
        }

        if (left)
        {
            /* Left-justified: output string, then pad */
            Xprintf_buffer_puts(buf, string, len);
            Xprintf_buffer_pad(buf, L_(' '), padlen);
        }
        else
        {
            /* Right-justified: pad, then output string */
            Xprintf_buffer_pad(buf, pad, padlen);
            Xprintf_buffer_puts(buf, string, len);
        }
    }
    else
    {
        /* No padding needed */
        Xprintf_buffer_puts(buf, string, len);
    }
    goto cont;

    LABEL(form_character) :
    /* Single character (c) */
    {
        char ch = (char)process_arg_int();
        if (width > 1)
        {
            if (left)
            {
                Xprintf_buffer_putc(buf, ch);
                Xprintf_buffer_pad(buf, L_(' '), width - 1);
            }
            else
            {
                Xprintf_buffer_pad(buf, L_(' '), width - 1);
                Xprintf_buffer_putc(buf, ch);
            }
        }
        else
        {
            Xprintf_buffer_putc(buf, ch);
        }
    }
    goto cont;

    LABEL(form_string) :
    /* String (s) */
    {
        const char *str = process_arg_string();
        if (str == NULL)
        {
            str = "(null)";
        }

        /* Get string length (limited by precision) */
        size_t slen;
        if (prec >= 0)
        {
            const char *end = memchr(str, '\0', prec);
            if (end)
            {
                slen = end - str;
            }
            else
            {
                slen = prec;
            }
        }
        else
        {
            slen = strlen(str);
        }

        /* Output with padding */
        if (width >= 0 && (size_t)width > slen)
        {
            size_t padlen = width - slen;
            if (left)
            {
                Xprintf_buffer_puts(buf, str, slen);
                Xprintf_buffer_pad(buf, L_(' '), padlen);
            }
            else
            {
                Xprintf_buffer_pad(buf, L_(' '), padlen);
                Xprintf_buffer_puts(buf, str, slen);
            }
        }
        else
        {
            Xprintf_buffer_puts(buf, str, slen);
        }
    }
    goto cont;

    LABEL(form_pointer) :
    /* Pointer (p) */
    {
        void *ptr = process_arg_pointer();
        number.longlong = (unsigned long long)(uintptr_t)ptr;

        /* Output "0x" prefix */
        string = workend;
        string = _itoa(number.longlong, string, 16, 0);

        /* Always show 0x for pointers */
        *--string = L_('x');
        *--string = L_('0');

        len = workend - string;

        /* Output with padding */
        if (width >= 0 && (size_t)width > len)
        {
            size_t padlen = width - len;
            if (left)
            {
                Xprintf_buffer_puts(buf, string, len);
                Xprintf_buffer_pad(buf, L_(' '), padlen);
            }
            else
            {
                Xprintf_buffer_pad(buf, L_(' '), padlen);
                Xprintf_buffer_puts(buf, string, len);
            }
        }
        else
        {
            Xprintf_buffer_puts(buf, string, len);
        }
    }
    goto cont;

    LABEL(form_number) :
    /* %n - store number of chars written */
    {
        if (is_longlong)
        {
            long long int *p = process_arg_long_long_int_ptr();
            *p = (long long int)buf->written;
        }
        else if (is_long_num)
        {
            long int *p = process_arg_long_int_ptr();
            *p = (long int)buf->written;
        }
        else if (is_char)
        {
            signed char *p = process_arg_char_ptr();
            *p = (signed char)buf->written;
        }
        else if (is_short)
        {
            short int *p = process_arg_short_int_ptr();
            *p = (short int)buf->written;
        }
        else
        {
            int *p = process_arg_int_ptr();
            *p = (int)buf->written;
        }
    }
    goto cont;

    LABEL(form_unknown) : /* Unknown format specifier - just print it */
                          Xprintf_buffer_putc(buf, L_('%'));
    Xprintf_buffer_putc(buf, spec_char);
    goto cont;
}