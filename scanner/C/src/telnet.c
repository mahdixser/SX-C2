#include "telnet.h"
#include "netutil.h"
#include <string.h>
#include <ctype.h>

#define IAC  0xFF
#define DONT 0xFE
#define DO   0xFD
#define WONT 0xFC
#define WILL 0xFB

static int iac_strip(sxi_sock_t s,
                     const unsigned char *raw, int rawlen,
                     unsigned char *dst,       int dstsz)
{
    int i   = 0;
    int out = 0;

    while (i < rawlen) {
        if ((unsigned char)raw[i] == IAC && i + 2 < rawlen) {
            unsigned char cmd  = raw[i + 1];
            unsigned char opt  = raw[i + 2];
            unsigned char resp[3];

            if (cmd == DO) {
                resp[0] = IAC; resp[1] = WONT; resp[2] = opt;
                send(s, (const char *)resp, 3, 0);
            } else if (cmd == WILL) {
                resp[0] = IAC; resp[1] = DONT; resp[2] = opt;
                send(s, (const char *)resp, 3, 0);
            }
            i += 3;
        } else if ((unsigned char)raw[i] == IAC && i + 1 < rawlen) {
            
            i += 2;
        } else {
            if (out < dstsz) {
                dst[out++] = raw[i];
            }
            i++;
        }
    }
    return out;
}

static int telnet_read_until(sxi_sock_t s,
                              char *dst, size_t dstsz,
                              const char **pats, int npats,
                              uint64_t timeout_ms)
{
    size_t   total    = 0;
    uint64_t deadline = sxi_now_ms() + timeout_ms;

    if (dstsz == 0) return 0;
    dst[0] = '\0';

    while (total < dstsz - 1) {
        unsigned char raw[512];
        unsigned char clean[512];
        int           n, cn, i;
        uint64_t      now    = sxi_now_ms();
        uint64_t      remain;

        if (now >= deadline) break;

        remain = deadline - now;

#ifdef SXI_WINDOWS
        {
            DWORD to = (DWORD)remain;
            setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&to, sizeof(to));
        }
#else
        {
            struct timeval tv;
            tv.tv_sec  = (long)(remain / 1000);
            tv.tv_usec = (long)((remain % 1000) * 1000);
            setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        }
#endif

        n = (int)recv(s, (char *)raw,
                      (int)SXI_MIN(sizeof(raw), dstsz - 1 - total), 0);
        if (n <= 0) break;

        cn = iac_strip(s, raw, n, clean, (int)sizeof(clean));
        if (cn <= 0) continue;

        
        {
            size_t copy = SXI_MIN((size_t)cn, dstsz - 1 - total);
            memcpy(dst + total, clean, copy);
            total += copy;
            dst[total] = '\0';
        }

        
        for (i = 0; i < npats; i++) {
            if (sxi_stristr(dst, pats[i])) return (int)total;
        }
    }
    return (int)total;
}

telnet_result_t telnet_try(const char *ip, uint16_t port,
                            const char *user, const char *pass,
                            uint64_t timeout_ms)
{
    sxi_sock_t  s;
    char        buf[4096];
    char        cmd[256];
    int         n;
    int         at_pass;

    static const char *LOGIN_PATS[]  = {
        "login:", "username:", "user:", "user name:" };
    static const char *PASS_PATS[]   = {
        "password:", "passcode:", "pass:" };
    static const char *SHELL_PATS[]  = {
        "# ", "$ ", "> ", "#\t", "$\t", "busybox",
        "/ #", "/# ", "~ #", "~$ ", "~ $" };
    static const char *FAIL_PATS[]   = {
        "incorrect", "failed", "invalid", "denied",
        "bad password", "authentication failed",
        "login failed", "access denied", "wrong",
        "login:", "username:" };

    
    static const char *ALL_INIT[]    = {
        "login:", "username:", "user:", "user name:",
        "password:", "passcode:", "pass:" };

    
    static const char *ALL_POST[32];
    int post_count;

    int i;

    
    post_count = 0;
    for (i = 0; i < (int)SXI_ARRAY_LEN(SHELL_PATS); i++)
        ALL_POST[post_count++] = SHELL_PATS[i];
    for (i = 0; i < (int)SXI_ARRAY_LEN(FAIL_PATS); i++)
        ALL_POST[post_count++] = FAIL_PATS[i];

    
    s = sxi_connect(ip, port, timeout_ms);
    if (s == SXI_INVALID_SOCK) return TELNET_CONN_FAIL;

    
    n = telnet_read_until(s, buf, sizeof(buf),
                          ALL_INIT, (int)SXI_ARRAY_LEN(ALL_INIT),
                          timeout_ms);
    if (n <= 0) {
        sxi_sock_close(s);
        return TELNET_NO_PROMPT;
    }

    
    at_pass = 0;
    for (i = 0; i < (int)SXI_ARRAY_LEN(PASS_PATS); i++) {
        if (sxi_stristr(buf, PASS_PATS[i])) { at_pass = 1; break; }
    }
    if (at_pass) {
        
        int has_login = 0;
        for (i = 0; i < (int)SXI_ARRAY_LEN(LOGIN_PATS); i++) {
            if (sxi_stristr(buf, LOGIN_PATS[i])) { has_login = 1; break; }
        }
        if (has_login) at_pass = 0;
    }

    
    if (!at_pass) {
        int len = snprintf(cmd, sizeof(cmd), "%s\r\n", user);
        if (sxi_send_all(s, cmd, (size_t)len, timeout_ms) < 0) {
            sxi_sock_close(s);
            return TELNET_WRONG;
        }

        
        n = telnet_read_until(s, buf, sizeof(buf),
                              PASS_PATS, (int)SXI_ARRAY_LEN(PASS_PATS),
                              timeout_ms * 2);
        if (n <= 0) {
            sxi_sock_close(s);
            return TELNET_WRONG;
        }
    }

    
    {
        int len = snprintf(cmd, sizeof(cmd), "%s\r\n", pass);
        if (sxi_send_all(s, cmd, (size_t)len, timeout_ms) < 0) {
            sxi_sock_close(s);
            return TELNET_WRONG;
        }
    }

    
    sxi_sleep_ms(300);

    
    n = telnet_read_until(s, buf, sizeof(buf),
                          ALL_POST, post_count,
                          timeout_ms * 2);
    if (n <= 0) {
        sxi_sock_close(s);
        return TELNET_WRONG;
    }

    
    for (i = 0; i < (int)SXI_ARRAY_LEN(FAIL_PATS); i++) {
        if (sxi_stristr(buf, FAIL_PATS[i])) {
            sxi_sock_close(s);
            return TELNET_WRONG;
        }
    }

    
    for (i = 0; i < (int)SXI_ARRAY_LEN(SHELL_PATS); i++) {
        if (sxi_stristr(buf, SHELL_PATS[i])) {
            sxi_sock_close(s);
            return TELNET_SUCCESS;
        }
    }

    
    sxi_send_all(s, "sh\r\n", 4, timeout_ms);
    sxi_sleep_ms(200);

    {
        static const char *verify_pats[] = { "#", "$", ">" };
        n = telnet_read_until(s, buf, sizeof(buf),
                              verify_pats, 3, timeout_ms);
        sxi_sock_close(s);
        if (n > 0 && (strchr(buf, '#') || strchr(buf, '$')))
            return TELNET_SUCCESS;
    }

    return TELNET_WRONG;
}
