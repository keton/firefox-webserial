/* Windows compatibility shims for firefox-webserial. */

#ifndef WEBSERIAL_WINCOMPAT_H
#define WEBSERIAL_WINCOMPAT_H

#ifdef _WIN32

#include <string.h>

/* strtok_r — thread-safe strtok. Same signature as Windows strtok_s. */
static inline char *strtok_r(char *str, const char *delim, char **saveptr) {
	return strtok_s(str, delim, saveptr);
}

#endif /* _WIN32 */
#endif /* WEBSERIAL_WINCOMPAT_H */
