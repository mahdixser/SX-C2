#pragma once

#if defined(_WIN32) || defined(_WIN64)
#   define SXI_WINDOWS 1
#   ifndef WIN32_LEAN_AND_MEAN
#       define WIN32_LEAN_AND_MEAN
#   endif
#   ifndef _WIN32_WINNT
#       define _WIN32_WINNT 0x0601   
#   endif
#   include <winsock2.h>
#   include <ws2tcpip.h>
#   include <windows.h>
#   pragma comment(lib, "Ws2_32.lib")
    typedef SOCKET          sxi_sock_t;
    typedef HANDLE          sxi_thread_t;
    typedef CRITICAL_SECTION sxi_mutex_t;
    typedef LONG            sxi_atomic_t;
#   define SXI_INVALID_SOCK  INVALID_SOCKET
#   define SXI_SOCK_ERR      SOCKET_ERROR
#   define sxi_sock_close(s) closesocket(s)
#   define sxi_sock_would_block() (WSAGetLastError() == WSAEWOULDBLOCK || \
                                    WSAGetLastError() == WSAEINPROGRESS)
#   define sxi_sleep_ms(ms)  Sleep(ms)
#   define snprintf          _snprintf_s
#   define strdup            _strdup
#else
#   define SXI_LINUX 1
#   include <unistd.h>
#   include <fcntl.h>
#   include <sys/socket.h>
#   include <sys/select.h>
#   include <netinet/in.h>
#   include <arpa/inet.h>
#   include <netdb.h>
#   include <errno.h>
#   include <pthread.h>
#   include <stdatomic.h>
    typedef int             sxi_sock_t;
    typedef pthread_t       sxi_thread_t;
    typedef pthread_mutex_t sxi_mutex_t;
    typedef atomic_int      sxi_atomic_t;
#   define SXI_INVALID_SOCK  (-1)
#   define SXI_SOCK_ERR      (-1)
#   define sxi_sock_close(s) close(s)
#   define sxi_sock_would_block() (errno == EAGAIN || errno == EWOULDBLOCK || \
                                    errno == EINPROGRESS)
static inline void sxi_sleep_ms_impl(unsigned long ms) {
    struct timespec ts;
    ts.tv_sec  = (time_t)(ms / 1000UL);
    ts.tv_nsec = (long)((ms % 1000UL) * 1000000UL);
    nanosleep(&ts, NULL);
}
#   define sxi_sleep_ms(ms)  sxi_sleep_ms_impl((unsigned long)(ms))
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <ctype.h>

#ifdef SXI_WINDOWS
static inline int  sxi_atomic_load(volatile sxi_atomic_t *a)   { return InterlockedAdd(a, 0); }
static inline int  sxi_atomic_add(volatile sxi_atomic_t *a, int v) { return InterlockedAdd(a, v); }
#else
static inline int  sxi_atomic_load(sxi_atomic_t *a)            { return atomic_load_explicit(a, memory_order_relaxed); }
static inline int  sxi_atomic_add(sxi_atomic_t *a, int v)      { return atomic_fetch_add_explicit(a, v, memory_order_relaxed) + v; }
#endif

#ifdef SXI_WINDOWS
static inline void sxi_mutex_init(sxi_mutex_t *m)   { InitializeCriticalSection(m); }
static inline void sxi_mutex_lock(sxi_mutex_t *m)   { EnterCriticalSection(m); }
static inline void sxi_mutex_unlock(sxi_mutex_t *m) { LeaveCriticalSection(m); }
static inline void sxi_mutex_destroy(sxi_mutex_t *m){ DeleteCriticalSection(m); }
#else
static inline void sxi_mutex_init(sxi_mutex_t *m)   { pthread_mutex_init(m, NULL); }
static inline void sxi_mutex_lock(sxi_mutex_t *m)   { pthread_mutex_lock(m); }
static inline void sxi_mutex_unlock(sxi_mutex_t *m) { pthread_mutex_unlock(m); }
static inline void sxi_mutex_destroy(sxi_mutex_t *m){ pthread_mutex_destroy(m); }
#endif

static inline int sxi_net_init(void) {
#ifdef SXI_WINDOWS
    WSADATA wd;
    return WSAStartup(MAKEWORD(2,2), &wd) == 0 ? 0 : -1;
#else
    return 0;
#endif
}
static inline void sxi_net_cleanup(void) {
#ifdef SXI_WINDOWS
    WSACleanup();
#endif
}

static inline uint64_t sxi_now_ms(void) {
#ifdef SXI_WINDOWS
    return (uint64_t)GetTickCount64();
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
#endif
}

#ifdef SXI_WINDOWS
typedef DWORD (WINAPI *sxi_thread_fn)(LPVOID);
static inline int sxi_thread_create(sxi_thread_t *t, sxi_thread_fn fn, void *arg) {
    *t = CreateThread(NULL, 0, fn, arg, 0, NULL);
    return (*t == NULL) ? -1 : 0;
}
static inline void sxi_thread_join(sxi_thread_t t) { WaitForSingleObject(t, INFINITE); CloseHandle(t); }
#else
typedef void *(*sxi_thread_fn)(void *);
static inline int sxi_thread_create(sxi_thread_t *t, sxi_thread_fn fn, void *arg) {
    return pthread_create(t, NULL, fn, arg);
}
static inline void sxi_thread_join(sxi_thread_t t) { pthread_join(t, NULL); }
#endif

#define SXI_ARRAY_LEN(a) (sizeof(a)/sizeof((a)[0]))
#define SXI_MIN(a,b)     ((a)<(b)?(a):(b))
#define SXI_MAX(a,b)     ((a)>(b)?(a):(b))
