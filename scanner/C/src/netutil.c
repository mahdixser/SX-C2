#include "netutil.h"
#include <string.h>
#include <ctype.h>

sxi_sock_t sxi_connect(const char *ip, uint16_t port, uint64_t timeout_ms)
{
    struct sockaddr_in addr;
    sxi_sock_t         s;
    int                rc;
    fd_set             wfds;
    struct timeval     tv;

    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(port);

#ifdef SXI_WINDOWS
    addr.sin_addr.s_addr = inet_addr(ip);
    if (addr.sin_addr.s_addr == INADDR_NONE) return SXI_INVALID_SOCK;
#else
    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) return SXI_INVALID_SOCK;
#endif

    s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == SXI_INVALID_SOCK) return SXI_INVALID_SOCK;

    
#ifdef SXI_WINDOWS
    {
        u_long nb = 1;
        ioctlsocket(s, FIONBIO, &nb);
    }
#else
    {
        int flags = fcntl(s, F_GETFL, 0);
        fcntl(s, F_SETFL, flags | O_NONBLOCK);
    }
#endif

    rc = connect(s, (struct sockaddr *)&addr, sizeof(addr));

#ifdef SXI_WINDOWS
    if (rc == SXI_SOCK_ERR && WSAGetLastError() != WSAEWOULDBLOCK) {
#else
    if (rc < 0 && !sxi_sock_would_block()) {
#endif
        sxi_sock_close(s);
        return SXI_INVALID_SOCK;
    }

    
    FD_ZERO(&wfds);
    FD_SET(s, &wfds);
    tv.tv_sec  = (long)(timeout_ms / 1000);
    tv.tv_usec = (long)((timeout_ms % 1000) * 1000);

    rc = select((int)s + 1, NULL, &wfds, NULL, &tv);
    if (rc <= 0) {
        sxi_sock_close(s);
        return SXI_INVALID_SOCK;
    }

    
    {
        int       err    = 0;
        socklen_t errlen = sizeof(err);
        getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &errlen);
        if (err != 0) {
            sxi_sock_close(s);
            return SXI_INVALID_SOCK;
        }
    }

    
#ifdef SXI_WINDOWS
    {
        u_long nb = 0;
        ioctlsocket(s, FIONBIO, &nb);
    }
#else
    {
        int flags = fcntl(s, F_GETFL, 0);
        fcntl(s, F_SETFL, flags & ~O_NONBLOCK);
    }
#endif

    
    {
#ifdef SXI_WINDOWS
        DWORD to = (DWORD)timeout_ms;
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof(to));
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char *)&to, sizeof(to));
#else
        struct timeval tov;
        tov.tv_sec  = (long)(timeout_ms / 1000);
        tov.tv_usec = (long)((timeout_ms % 1000) * 1000);
        setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tov, sizeof(tov));
        setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tov, sizeof(tov));
#endif
    }

    return s;
}

int sxi_send_all(sxi_sock_t s, const char *buf, size_t len, uint64_t timeout_ms)
{
    size_t sent = 0;
    uint64_t deadline = sxi_now_ms() + timeout_ms;

    while (sent < len) {
        int n;
        if (sxi_now_ms() > deadline) return -1;
        n = (int)send(s, buf + sent, (int)(len - sent), 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

int sxi_read_until(sxi_sock_t s, char *dst, size_t dstsz,
                   const char **pats, int npats, uint64_t timeout_ms)
{
    size_t   total    = 0;
    uint64_t deadline = sxi_now_ms() + timeout_ms;

    if (dstsz == 0) return 0;
    dst[0] = '\0';

    while (total < dstsz - 1) {
        int     n;
        int     i;
        char    tmp[512];
        size_t  chunk;
        uint64_t now = sxi_now_ms();

        if (now >= deadline) break;

        
        {
            uint64_t remain = deadline - now;
#ifdef SXI_WINDOWS
            DWORD to = (DWORD)remain;
            setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof(to));
#else
            struct timeval tv;
            tv.tv_sec  = (long)(remain / 1000);
            tv.tv_usec = (long)((remain % 1000) * 1000);
            setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
        }

        chunk = SXI_MIN(sizeof(tmp), dstsz - 1 - total);
        n     = (int)recv(s, tmp, (int)chunk, 0);

        if (n <= 0) break;

        memcpy(dst + total, tmp, (size_t)n);
        total += (size_t)n;
        dst[total] = '\0';

        
        for (i = 0; i < npats; i++) {
            if (sxi_stristr(dst, pats[i])) return (int)total;
        }
    }
    return (total > 0) ? (int)total : 0;
}

int sxi_read_raw(sxi_sock_t s, char *dst, size_t len, uint64_t timeout_ms)
{
    size_t   total    = 0;
    uint64_t deadline = sxi_now_ms() + timeout_ms;

    while (total < len) {
        int     n;
        uint64_t now = sxi_now_ms();
        if (now >= deadline) break;

        {
            uint64_t remain = deadline - now;
#ifdef SXI_WINDOWS
            DWORD to = (DWORD)remain;
            setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof(to));
#else
            struct timeval tv;
            tv.tv_sec  = (long)(remain / 1000);
            tv.tv_usec = (long)((remain % 1000) * 1000);
            setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
        }

        n = (int)recv(s, dst + total, (int)(len - total), 0);
        if (n <= 0) break;
        total += (size_t)n;
    }
    return (int)total;
}

static const char B64[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

void sxi_b64_encode(const char *src, size_t srclen, char *dst)
{
    const unsigned char *s = (const unsigned char *)src;
    size_t i   = 0;
    size_t out = 0;

    while (i < srclen) {
        unsigned int b0 = s[i++];
        unsigned int b1 = (i < srclen) ? s[i++] : 0;
        unsigned int b2 = (i < srclen) ? s[i++] : 0;
        unsigned int n  = (b0 << 16) | (b1 << 8) | b2;

        dst[out++] = B64[(n >> 18) & 63];
        dst[out++] = B64[(n >> 12) & 63];
        dst[out++] = (i - 2 < srclen + 2) ? B64[(n >> 6) & 63] : '=';
        dst[out++] = (i - 1 < srclen + 2) ? B64[(n >> 0) & 63] : '=';
    }
    dst[out] = '\0';

    
    {
        size_t pad = (3 - srclen % 3) % 3;
        if (pad >= 1) dst[out - 1] = '=';
        if (pad >= 2) dst[out - 2] = '=';
    }
}

const char *sxi_stristr(const char *hay, const char *needle)
{
    size_t nlen;
    if (!hay || !needle) return NULL;
    nlen = strlen(needle);
    if (nlen == 0) return hay;

    for (; *hay; hay++) {
        size_t i;
        for (i = 0; i < nlen; i++) {
            if (tolower((unsigned char)hay[i]) !=
                tolower((unsigned char)needle[i])) break;
        }
        if (i == nlen) return hay;
    }
    return NULL;
}

int sxi_html_attr(const char *html, const char *attr, char *dst, size_t dstsz)
{
    char        needle[64];
    const char *p;
    char        q;
    size_t      len;

    if (dstsz == 0) return 0;
    dst[0] = '\0';

    
    snprintf(needle, sizeof(needle), "%s=\"", attr);
    p = sxi_stristr(html, needle);
    if (p) { p += strlen(needle); q = '"'; goto found; }

    
    snprintf(needle, sizeof(needle), "%s='", attr);
    p = sxi_stristr(html, needle);
    if (p) { p += strlen(needle); q = '\''; goto found; }

    return 0;

found:
    {
        const char *end = strchr(p, q);
        if (!end) return 0;
        len = SXI_MIN((size_t)(end - p), dstsz - 1);
        memcpy(dst, p, len);
        dst[len] = '\0';
        return 1;
    }
}

int sxi_html_field(const char *html, const char **cands, int ncand,
                   char *dst, size_t dstsz)
{
    int i;
    if (dstsz == 0) return 0;
    dst[0] = '\0';

    for (i = 0; i < ncand; i++) {
        char pat1[64], pat2[64], pat3[64];
        snprintf(pat1, sizeof(pat1), "name=\"%s\"", cands[i]);
        snprintf(pat2, sizeof(pat2), "name='%s'",  cands[i]);
        snprintf(pat3, sizeof(pat3), "name=%s",    cands[i]);
        if (sxi_stristr(html, pat1) ||
            sxi_stristr(html, pat2) ||
            sxi_stristr(html, pat3)) {
            strncpy(dst, cands[i], dstsz - 1);
            dst[dstsz - 1] = '\0';
            return 1;
        }
    }
    return 0;
}
