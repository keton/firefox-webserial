/* Windows compatibility shims for firefox-webserial. */

#ifndef WEBSERIAL_WINCOMPAT_H
#define WEBSERIAL_WINCOMPAT_H

#ifdef _WIN32

#include <string.h>

/* strtok_r — thread-safe strtok. Implemented with standard C only. */
static inline char *strtok_r(char *str, const char *delim, char **saveptr) {
	char *end;

	if (str == NULL)
		str = *saveptr;

	if (str == NULL)
		return NULL;

	/* Skip leading delimiters. */
	str += strspn(str, delim);
	if (*str == '\0') {
		*saveptr = NULL;
		return NULL;
	}

	/* Find end of token. */
	end = str + strcspn(str, delim);
	if (*end == '\0') {
		*saveptr = NULL;
	} else {
		*end = '\0';
		*saveptr = end + 1;
	}

	return str;
}

#endif /* _WIN32 */
#endif /* WEBSERIAL_WINCOMPAT_H */
