#pragma once
#include <stddef.h>

typedef enum { Q_PAYLOAD, Q_WAIT } q_kind_t;

typedef struct {
    q_kind_t kind;
    char     path[256];
    char     base[64];
    unsigned ms;
} q_entry_t;

typedef struct {
    q_entry_t v[MAREA_MAX_QUEUE];
    size_t    n;
} queue_t;

/* Parse a queue file. Returns 0 on success, negative on error. */
int  queue_load(queue_t *q, const char *file);

/* Run the queue against 127.0.0.1:MAREA_PORT_ELFLDR. Returns count sent. */
int  queue_run(const queue_t *q);

/* Resolve the queue file: USB roots first, then MAREA_QUEUE. */
const char *queue_find(void);
