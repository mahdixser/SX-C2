#pragma once
#include "platform.h"

sxi_sock_t sxi_connect(const char *ip, uint16_t port, uint64_t timeout_ms);

int sxi_send_all(sxi_sock_t s, const char *buf, size_t len, uint64_t timeout_ms);

int sxi_read_until(sxi_sock_t s, char *dst, size_t dstsz,
                   const char **pats, int npats, uint64_t timeout_ms);

int sxi_read_raw(sxi_sock_t s, char *dst, size_t len, uint64_t timeout_ms);

void sxi_b64_encode(const char *src, size_t srclen, char *dst);

const char *sxi_stristr(const char *haystack, const char *needle);

int sxi_html_attr(const char *html, const char *attr, char *dst, size_t dstsz);

int sxi_html_field(const char *html, const char **candidates, int ncand,
                   char *dst, size_t dstsz);
