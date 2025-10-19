/* printf implementation - wrapper around vfprintf.
   Following glibc structure.  */

#include <stdarg.h>
#include <stdio.h>

/* Forward declaration of internal vfprintf */
int __vfprintf_internal(FILE *s, const char *format, va_list ap);

/* Write formatted output to stdout from the format string FORMAT.  */
int
__printf(const char *format, ...)
{
    va_list arg;
    int done;

    va_start(arg, format);
    done = __vfprintf_internal(stdout, format, arg);
    va_end(arg);

    return done;
}

/* vprintf - variadic version */
int
__vprintf(const char *format, va_list ap)
{
    return __vfprintf_internal(stdout, format, ap);
}

/* fprintf - output to specific file stream */
int
__fprintf(FILE *stream, const char *format, ...)
{
    va_list arg;
    int done;

    va_start(arg, format);
    done = __vfprintf_internal(stream, format, arg);
    va_end(arg);

    return done;
}

/* vfprintf - variadic version of fprintf */
int
__vfprintf(FILE *stream, const char *format, va_list ap)
{
    return __vfprintf_internal(stream, format, ap);
}