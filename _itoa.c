/* Internal function for converting integers to ASCII.
   Simplified version following glibc structure.  */

#include "_itoa.h"

/* Digit characters for conversion */
static const char digits_lower[] = "0123456789abcdefghijklmnopqrstuvwxyz";
static const char digits_upper[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

/* Convert unsigned long long to string.
   BUF points to the END of the buffer (write backwards).
   Returns pointer to the start of the converted string.  */
char *
_itoa(unsigned long long value, char *buf, unsigned int base, int uppercase)
{
    const char *digits = uppercase ? digits_upper : digits_lower;
    char *bp = buf;

    /* Special case: zero */
    if (value == 0) {
        *--bp = '0';
        return bp;
    }

    /* Convert to string (backwards) */
    while (value != 0) {
        *--bp = digits[value % base];
        value /= base;
    }

    return bp;
}

/* Word-sized version for optimization (like glibc).
   BUF points to the END of the buffer (write backwards).
   Returns pointer to the start of the converted string.  */
char *
_itoa_word(unsigned long value, char *buf, unsigned int base, int uppercase)
{
    const char *digits = uppercase ? digits_upper : digits_lower;
    char *bp = buf;

    /* Special case: zero */
    if (value == 0) {
        *--bp = '0';
        return bp;
    }

    /* Convert to string (backwards) */
    while (value != 0) {
        *--bp = digits[value % base];
        value /= base;
    }

    return bp;
}