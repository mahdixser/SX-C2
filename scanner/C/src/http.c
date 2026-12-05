#include "http.h"
#include "netutil.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

static int http_req(const char *ip, uint16_t port,
                    const char *request,
                    char *resp, size_t respsz,
                    uint64_t timeout_ms)
{
    sxi_sock_t s;
    int        n;

    s = sxi_connect(ip, port, timeout_ms);
    if (s == SXI_INVALID_SOCK) return -1;

    if (sxi_send_all(s, request, strlen(request), timeout_ms) < 0) {
        sxi_sock_close(s);
        return -1;
    }

    n = sxi_read_raw(s, resp, (int)(respsz - 1), timeout_ms);
    sxi_sock_close(s);

    if (n <= 0) return -1;
    resp[n] = '\0';
    return n;
}

static void get_status_line(const char *resp, char *out, size_t outsz)
{
    size_t i;
    const char *end;
    size_t len;

    out[0] = '\0';
    end = strchr(resp, '\n');
    if (!end) end = resp + strlen(resp);
    len = SXI_MIN((size_t)(end - resp), outsz - 1);
    memcpy(out, resp, len);
    out[len] = '\0';

    
    for (i = 0; i < len; i++)
        out[i] = (char)tolower((unsigned char)out[i]);
}

static int location_is_login(const char *resp)
{
    const char *loc = sxi_stristr(resp, "location:");
    if (!loc) return 0;
    loc += 9;
    return (sxi_stristr(loc, "login")  ||
            sxi_stristr(loc, "signin") ||
            sxi_stristr(loc, "auth"));
}

auth_type_t http_detect_auth(const char *ip, uint16_t port,
                              uint64_t timeout_ms, auth_info_t *info)
{
    char req[512], resp[8192], status[256];

    static const char *user_cands[] = {
        "username","user","login","name","loginname" };
    static const char *pass_cands[] = {
        "password","pass","passwd","pwd" };

    snprintf(req, sizeof(req),
        "GET / HTTP/1.0\r\nHost: %s:%u\r\nConnection: close\r\n\r\n",
        ip, (unsigned)port);

    if (http_req(ip, port, req, resp, sizeof(resp), timeout_ms) < 0)
        return AUTH_UNKNOWN;

    get_status_line(resp, status, sizeof(status));

    
    if (strstr(status, "401") && sxi_stristr(resp, "www-authenticate: basic")) {
        info->type = AUTH_BASIC;
        return AUTH_BASIC;
    }

    
    if (sxi_stristr(resp, "<form") && sxi_stristr(resp, "password")) {
        info->type = AUTH_FORM;

        
        if (!sxi_html_attr(resp, "action", info->action, sizeof(info->action)))
            strcpy(info->action, "/");

        
        if (!sxi_html_field(resp, user_cands,
                            (int)SXI_ARRAY_LEN(user_cands),
                            info->user_field, sizeof(info->user_field)))
            strcpy(info->user_field, "username");

        
        if (!sxi_html_field(resp, pass_cands,
                            (int)SXI_ARRAY_LEN(pass_cands),
                            info->pass_field, sizeof(info->pass_field)))
            strcpy(info->pass_field, "password");

        return AUTH_FORM;
    }

    info->type = AUTH_UNKNOWN;
    return AUTH_UNKNOWN;
}

http_result_t http_basic_try(const char *ip, uint16_t port,
                              const char *user, const char *pass,
                              uint64_t timeout_ms)
{
    char   cred_raw[256], cred_b64[512];
    char   req[1024], resp[4096], status[256];

    snprintf(cred_raw, sizeof(cred_raw), "%s:%s", user, pass);
    sxi_b64_encode(cred_raw, strlen(cred_raw), cred_b64);

    snprintf(req, sizeof(req),
        "GET / HTTP/1.0\r\n"
        "Host: %s:%u\r\n"
        "Authorization: Basic %s\r\n"
        "Connection: close\r\n\r\n",
        ip, (unsigned)port, cred_b64);

    if (http_req(ip, port, req, resp, sizeof(resp), timeout_ms) < 0)
        return HTTP_CONN_FAIL;

    get_status_line(resp, status, sizeof(status));

    if (strstr(status, "200")) return HTTP_SUCCESS;
    if (strstr(status, "401")) return HTTP_WRONG;

    if (strstr(status, "302") || strstr(status, "301")) {
        if (!location_is_login(resp)) return HTTP_SUCCESS;
    }

    return HTTP_WRONG;
}

http_result_t http_form_try(const char *ip, uint16_t port,
                             const char *user, const char *pass,
                             const auth_info_t *info,
                             uint64_t timeout_ms)
{
    char   body[512], req[2048], resp[4096], status[256];
    int    blen;

    static const char *fail_body[] = {
        "invalid","incorrect","wrong","failed","error",
        "unauthorized","denied","bad credentials" };
    static const char *ok_body[] = {
        "logout","dashboard","welcome","home","main",
        "setting","config","status","overview","system" };

    blen = snprintf(body, sizeof(body), "%s=%s&%s=%s",
                    info->user_field, user,
                    info->pass_field, pass);

    snprintf(req, sizeof(req),
        "POST %s HTTP/1.0\r\n"
        "Host: %s:%u\r\n"
        "Content-Type: application/x-www-form-urlencoded\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n\r\n%s",
        info->action, ip, (unsigned)port, blen, body);

    if (http_req(ip, port, req, resp, sizeof(resp), timeout_ms) < 0)
        return HTTP_CONN_FAIL;

    get_status_line(resp, status, sizeof(status));

    
    {
        int i;
        for (i = 0; i < (int)SXI_ARRAY_LEN(fail_body); i++)
            if (sxi_stristr(resp, fail_body[i])) return HTTP_WRONG;
    }

    if (strstr(status, "200")) {
        int i;
        for (i = 0; i < (int)SXI_ARRAY_LEN(ok_body); i++)
            if (sxi_stristr(resp, ok_body[i])) return HTTP_SUCCESS;
        return HTTP_WRONG;
    }

    if (strstr(status, "302") || strstr(status, "301")) {
        if (!location_is_login(resp)) return HTTP_SUCCESS;
    }

    return HTTP_WRONG;
}
