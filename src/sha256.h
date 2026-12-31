#pragma once
#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint32_t s[8];
    uint64_t len;
    uint8_t  buf[64];
    size_t   fill;
} sha256_ctx;

void sha256_init(sha256_ctx *c);
void sha256_update(sha256_ctx *c, const void *data, size_t len);
void sha256_final(sha256_ctx *c, uint8_t out[32]);
