#pragma once
#include <stddef.h>
#include <sys/socket.h>
#include "marea.h"

void  log_line(const char *fmt, ...);
void  log_subscribe(int fd);
void  log_unsubscribe(int fd);

int   bind_loopback(uint16_t port);
void  http_ok(int fd, const char *ctype, const char *body, size_t len);
void  http_err(int fd, int code, const char *msg);
int   http_read_request(int fd, char *method, size_t mlen,
                        char *path, size_t plen, size_t *body_len);

int   mkdir_p(const char *path);
int   read_file(const char *path, void **buf, size_t *len);
int   write_file(const char *path, const void *buf, size_t len);

int   sha256_file(const char *path, char out_hex[65]);
int   sha256_verify(const char *path);   /* reads <path>.sha256, fail closed */
const char *base_name(const char *path);
const char *mime_for(const char *path);
