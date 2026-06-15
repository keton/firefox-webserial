/*
 * pthread.h shim for firefox-webserial (Windows).
 * Covers the pthread subset used by firefox-webserial and wsServer.
 *
 * On POSIX: delegates to system <pthread.h> via #include_next.
 * On Windows: wraps Windows threading and synchronization APIs.
 */
#ifndef WEBSERIAL_PTHREAD_H
#define WEBSERIAL_PTHREAD_H

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#undef WIN32_LEAN_AND_MEAN

#include <time.h>

/* ---- Threads ---- */

typedef HANDLE pthread_t;

typedef struct {
	void *dummy;
} pthread_attr_t;

#define PTHREAD_CANCEL_ASYNCHRONOUS 0
#define PTHREAD_CANCEL_DEFERRED     0
#define PTHREAD_CANCEL_ENABLE       0
#define PTHREAD_CANCEL_DISABLE      0

static inline int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
	void *(*start_routine)(void *), void *arg) {
	(void)attr;
	*thread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)start_routine,
	                       arg, 0, NULL);
	return *thread ? 0 : -1;
}

static inline int pthread_cancel(pthread_t thread) {
	TerminateThread(thread, 0);
	CloseHandle(thread);
	return 0;
}

static inline int pthread_setcanceltype(int type, int *oldtype) {
	(void)type; (void)oldtype;
	return 0;
}

static inline int pthread_setcancelstate(int state, int *oldstate) {
	(void)state; (void)oldstate;
	return 0;
}

static inline int pthread_join(pthread_t thread, void **retval) {
	WaitForSingleObject(thread, INFINITE);
	if (retval) *retval = NULL;
	CloseHandle(thread);
	return 0;
}

static inline int pthread_attr_init(pthread_attr_t *attr) {
	(void)attr; return 0;
}

static inline int pthread_attr_destroy(pthread_attr_t *attr) {
	(void)attr; return 0;
}

static inline int pthread_attr_setdetachstate(pthread_attr_t *attr, int detach) {
	(void)attr; (void)detach; return 0;
}

static inline int pthread_detach(pthread_t thread) {
	CloseHandle(thread);
	return 0;
}

/* ---- Mutexes ---- */

typedef CRITICAL_SECTION pthread_mutex_t;

#define PTHREAD_MUTEX_INITIALIZER {0}

static inline int pthread_mutex_init(pthread_mutex_t *mutex, const void *attr) {
	(void)attr;
	InitializeCriticalSection(mutex);
	return 0;
}

static inline int pthread_mutex_destroy(pthread_mutex_t *mutex) {
	DeleteCriticalSection(mutex);
	return 0;
}

static inline int pthread_mutex_lock(pthread_mutex_t *mutex) {
	EnterCriticalSection(mutex);
	return 0;
}

static inline int pthread_mutex_unlock(pthread_mutex_t *mutex) {
	LeaveCriticalSection(mutex);
	return 0;
}

/* ---- Condition variables ---- */

typedef CONDITION_VARIABLE pthread_cond_t;

static inline int pthread_cond_init(pthread_cond_t *cond, const void *attr) {
	(void)attr;
	InitializeConditionVariable(cond);
	return 0;
}

static inline int pthread_cond_destroy(pthread_cond_t *cond) {
	(void)cond;
	return 0;
}

static inline int pthread_cond_signal(pthread_cond_t *cond) {
	WakeConditionVariable(cond);
	return 0;
}

static inline int pthread_cond_timedwait(pthread_cond_t *cond,
	pthread_mutex_t *mutex, const struct timespec *abstime) {
	/* Convert absolute timespec to relative milliseconds for SleepConditionVariableCS */
	FILETIME ft_now, ft_abs;
	ULARGE_INTEGER uli_now, uli_abs;
	GetSystemTimeAsFileTime(&ft_now);

	/* Convert timespec to FILETIME (100-ns intervals since 1601-01-01) */
	uli_abs.QuadPart = (ULONGLONG)abstime->tv_sec * 10000000ULL
	                 + (ULONGLONG)abstime->tv_nsec / 100ULL
	                 + 116444736000000000ULL;
	uli_now.LowPart  = ft_now.dwLowDateTime;
	uli_now.HighPart = ft_now.dwHighDateTime;

	if (uli_abs.QuadPart <= uli_now.QuadPart) {
		/* Already past the absolute time */
		return 0;
	}

	ULONGLONG delta_100ns = uli_abs.QuadPart - uli_now.QuadPart;
	DWORD ms = (DWORD)(delta_100ns / 10000ULL);
	if (ms == 0) ms = 1;

	if (SleepConditionVariableCS(cond, mutex, ms))
		return 0;
	/* ETIMEDOUT — return non-zero to match pthreads convention */
	return -1;
}

/* ---- clock_gettime ---- */

#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1

typedef int clockid_t;

static inline int clock_gettime(clockid_t clk_id, struct timespec *tp) {
	FILETIME ft;
	ULARGE_INTEGER uli;
	GetSystemTimeAsFileTime(&ft);
	uli.LowPart  = ft.dwLowDateTime;
	uli.HighPart = ft.dwHighDateTime;

	/* FILETIME is 100-ns intervals since 1601-01-01.
	 * Convert to seconds + nanoseconds since 1970-01-01. */
	ULONGLONG ticks = uli.QuadPart - 116444736000000000ULL;
	tp->tv_sec  = (time_t)(ticks / 10000000ULL);
	tp->tv_nsec = (long)((ticks % 10000000ULL) * 100ULL);

	(void)clk_id;
	return 0;
}

#else
/* ---- POSIX: delegate to system ---- */
#include_next <pthread.h>
#endif

#endif /* WEBSERIAL_PTHREAD_H */
