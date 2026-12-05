#pragma once
#include "platform.h"

typedef enum {
    AUTH_UNKNOWN  = 0,
    AUTH_BASIC    = 1,
    AUTH_FORM     = 2,
} auth_type_t;

typedef struct {
    auth_type_t type;
    char        action[256];
    char        user_field[64];
    char        pass_field[64];
} auth_info_t;

typedef enum {
    HTTP_SUCCESS   = 0,
    HTTP_WRONG     = 1,
    HTTP_CONN_FAIL = 2,
} http_result_t;

auth_type_t http_detect_auth(const char *ip, uint16_t port,
                              uint64_t timeout_ms, auth_info_t *info);

http_result_t http_basic_try(const char *ip, uint16_t port,
                              const char *user, const char *pass,
                              uint64_t timeout_ms);

http_result_t http_form_try(const char *ip, uint16_t port,
                             const char *user, const char *pass,
                             const auth_info_t *info,
                             uint64_t timeout_ms);
