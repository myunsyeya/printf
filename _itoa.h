/* Internal function for converting integers to ASCII.
   Simplified version following glibc structure.  */

#ifndef _ITOA_H
#define _ITOA_H

#include <stdint.h>
#include <stddef.h>

/* Convert VALUE to a string in base BASE, storing the result in BUF.
   BUF points to the END of the buffer.
   Returns a pointer to the beginning of the converted string.
   UPPERCASE indicates whether to use uppercase letters for bases > 10.

   This follows glibc's convention of writing backwards into the buffer.  */
char *_itoa(unsigned long long value, char *buf, unsigned int base, int uppercase);

/* Word-sized version (for optimization, like glibc) */
char *_itoa_word(unsigned long value, char *buf, unsigned int base, int uppercase);

#endif /* _ITOA_H */