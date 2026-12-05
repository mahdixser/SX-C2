#pragma once
#include "platform.h"

typedef enum {
    TELNET_SUCCESS   = 0,
    TELNET_WRONG     = 1,
    TELNET_NO_PROMPT = 2,
    TELNET_CONN_FAIL = 3,
} telnet_result_t;

telnet_result_t telnet_try(const char *ip, uint16_t port,
                            const char *user, const char *pass,
                            uint64_t timeout_ms);
