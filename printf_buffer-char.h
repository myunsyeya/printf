/* Buffer implementation for printf (char version).
   Following glibc structure with error handling and auto-flush.  */

#ifndef PRINTF_BUFFER_CHAR_H
# define PRINTF_BUFFER_CHAR_H

# include <stddef.h>
# include <string.h>
# include <stdbool.h>
# include <stdio.h>

/* Character type and basic operations */
# define CHAR_T char
# define UCHAR_T unsigned char
# define INT_T int

/* String operations */
# define MEMCPY memcpy
# define MEMSET memset
# define STRLEN strlen
# define STRNLEN strnlen

/* Prefix for function names */
# define Xprintf(name) __printf_##name

/* Literal character */
# define L_(ch) ch

/* Check if character is digit */
# define ISDIGIT(ch) ((unsigned int)((ch) - '0') < 10)

/* Buffer size (design decision: 4096 bytes) */
# define PRINTF_BUFFER_SIZE 4096

/* Buffer structure for output management (following glibc)

   Key fields:
   - write_ptr, write_end, write_base: buffer pointers
   - written: virtual count (how much we *tried* to write)
   - has_error: error flag (set on write failure, checked at end)
   - fp: associated FILE* for flushing

   Design philosophy (from glibc):
   - Errors are recorded but don't stop processing (va_list integrity!)
   - Auto-flush when buffer is full
   - Final error check happens in done() function */
struct Xprintf_buffer {
    char *write_ptr;      /* Current write position */
    char *write_end;      /* End of buffer */
    char *write_base;     /* Start of buffer */
    size_t written;       /* Total bytes written (virtual count) */
    bool has_error;       /* Error flag (glibc style) */
    FILE *fp;             /* Associated FILE* for flushing */
};

/* Forward declaration for flush function */
static void Xprintf_buffer_flush(struct Xprintf_buffer *buf);

/* Initialize buffer */
static inline void
Xprintf_buffer_init(struct Xprintf_buffer *buf, char *base, size_t size, FILE *fp)
{
    buf->write_base = base;
    buf->write_ptr = base;
    buf->write_end = base + size;
    buf->written = 0;
    buf->has_error = false;
    buf->fp = fp;
}

/* Flush buffer to FILE* (following glibc pattern)
   - Writes accumulated data to FILE*
   - Sets has_error flag on failure
   - Resets write_ptr (even on error, to continue processing) */
static void
Xprintf_buffer_flush(struct Xprintf_buffer *buf)
{
    if (buf->has_error) {
        /* Already in error state, don't try to flush */
        return;
    }

    size_t to_write = buf->write_ptr - buf->write_base;
    if (to_write > 0 && buf->fp != NULL) {
        size_t written_count = fwrite(buf->write_base, 1, to_write, buf->fp);
        if (written_count != to_write) {
            /* Write failed - set error flag (glibc style)
               Note: We DON'T return early! Continue processing.
               This ensures all va_args are consumed properly. */
            buf->has_error = true;
        }
    }

    /* Reset buffer pointer (even on error) */
    buf->write_ptr = buf->write_base;
}

/* Write single character (with auto-flush on overflow) */
static inline void
Xprintf_buffer_putc(struct Xprintf_buffer *buf, char ch)
{
    /* Check if buffer is full - flush if needed */
    if (buf->write_ptr >= buf->write_end) {
        Xprintf_buffer_flush(buf);
    }

    /* Write character if space available */
    if (buf->write_ptr < buf->write_end) {
        *buf->write_ptr++ = ch;
    }

    /* Always increment virtual count (glibc style) */
    buf->written++;
}

/* Write string (with auto-flush on overflow) */
static inline void
Xprintf_buffer_puts(struct Xprintf_buffer *buf, const char *str, size_t len)
{
    size_t remaining = len;
    const char *ptr = str;

    while (remaining > 0) {
        size_t available = buf->write_end - buf->write_ptr;

        /* Flush if buffer is full */
        if (available == 0) {
            Xprintf_buffer_flush(buf);
            available = buf->write_end - buf->write_ptr;
        }

        /* Write what fits */
        size_t to_write = remaining < available ? remaining : available;
        if (to_write > 0) {
            MEMCPY(buf->write_ptr, ptr, to_write);
            buf->write_ptr += to_write;
            ptr += to_write;
            remaining -= to_write;
        } else {
            /* No space and flush failed - break to avoid infinite loop */
            break;
        }
    }

    /* Always increment virtual count by total length */
    buf->written += len;
}

/* Write padding characters (with auto-flush on overflow) */
static inline void
Xprintf_buffer_pad(struct Xprintf_buffer *buf, char ch, size_t count)
{
    size_t remaining = count;

    while (remaining > 0) {
        size_t available = buf->write_end - buf->write_ptr;

        /* Flush if buffer is full */
        if (available == 0) {
            Xprintf_buffer_flush(buf);
            available = buf->write_end - buf->write_ptr;
        }

        /* Write what fits */
        size_t to_write = remaining < available ? remaining : available;
        if (to_write > 0) {
            MEMSET(buf->write_ptr, ch, to_write);
            buf->write_ptr += to_write;
            remaining -= to_write;
        } else {
            /* No space and flush failed */
            break;
        }
    }

    /* Always increment virtual count by total count */
    buf->written += count;
}

/* Check if buffer has error (glibc style) */
static inline bool
Xprintf_buffer_has_failed(struct Xprintf_buffer *buf)
{
    return buf->has_error;
}

/* Final flush and return result (glibc style done() function)
   - Flushes remaining data
   - Checks error flag
   - Returns -1 on error, written count on success
   - This is where we finally check for errors after processing all va_args */
static inline int
Xprintf_buffer_done(struct Xprintf_buffer *buf)
{
    /* Flush any remaining data */
    Xprintf_buffer_flush(buf);

    /* Return -1 on error (glibc pattern) */
    if (buf->has_error) {
        return -1;
    }

    /* Check for overflow (written > INT_MAX) */
    if (buf->written > (size_t)0x7FFFFFFF) {
        return -1;  /* EOVERFLOW */
    }

    return (int)buf->written;
}

#endif /* PRINTF_BUFFER_CHAR_H */
