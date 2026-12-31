/* marea-pldmgr — payload manager daemon, 127.0.0.1:8084.
 *
 * The Payloads tab is served here and owns ordering, staging, delays and
 * hashes. Chain controls live on their own tab so exploit timing never
 * shares a surface with queue edits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/stat.h>

#include <ps5/kernel.h>
#include <ps5/jbc.h>
#include <ps5/payload.h>

#include "common.h"
#include "autoload.h"

static queue_t q;
static pthread_mutex_t q_mu = PTHREAD_MUTEX_INITIALIZER;

/* ---------- helpers ---------- */

static void save_queue(void)
{
    mkdir_p(MAREA_STAGE);
    FILE *f = fopen(MAREA_QUEUE, "w");
    if (!f) return;
    for (size_t i = 0; i < q.n; i++) {
        if (q.v[i].kind == Q_WAIT) fprintf(f, "!%u\n", q.v[i].ms);
        else fprintf(f, "%s\n", q.v[i].base);
    }
    fclose(f);
}

static void json_escape(const char *in, char *out, size_t olen)
{
    size_t o = 0;
    for (; *in && o + 2 < olen; in++) {
        if (*in == '"' || *in == '\\') { out[o++] = '\\'; out[o++] = *in; }
        else if ((unsigned char)*in < 0x20) { out[o++] = ' '; }
        else out[o++] = *in;
    }
    out[o] = 0;
}

static void api_list(int c)
{
    char *body = malloc(64 * 1024);
    if (!body) { http_err(c, 500, "oom"); return; }

    size_t o = 0;
    o += (size_t)snprintf(body + o, 64 * 1024 - o, "{\"payloads\":[");
    int first = 1;

    pthread_mutex_lock(&q_mu);
    for (size_t i = 0; i < q.n; i++) {
        if (q.v[i].kind == Q_WAIT) continue;
        char name[128], hex[65] = "";
        json_escape(q.v[i].base, name, sizeof name);
        sha256_file(q.v[i].path, hex);

        struct stat st;
        long sz = stat(q.v[i].path, &st) == 0 ? (long)st.st_size : 0;

        o += (size_t)snprintf(body + o, 64 * 1024 - o,
            "%s{\"name\":\"%s\",\"size\":%ld,\"sha256\":\"%s\",\"order\":%zu}",
            first ? "" : ",", name, sz, hex, i);
        first = 0;
    }
    pthread_mutex_unlock(&q_mu);

    o += (size_t)snprintf(body + o, 64 * 1024 - o, "]}");
    http_ok(c, "application/json", body, o);
    free(body);
}

static void api_upload(int c, size_t blen)
{
    if (!blen || blen > MAREA_MAX_IMAGE) { http_err(c, 413, "too big"); return; }

    /* body follows the headers already consumed by http_read_request */
    unsigned char *b = malloc(blen);
    if (!b) { http_err(c, 500, "oom"); return; }

    size_t got = 0;
    while (got < blen) {
        ssize_t r = recv(c, b + got, blen - got, 0);
        if (r <= 0) break;
        got += (size_t)r;
    }

    char name[64] = "upload.elf";
    /* filename comes from a query param the UI always sets */
    mkdir_p(MAREA_STAGE);

    char path[300];
    snprintf(path, sizeof path, "%s/%s", MAREA_STAGE, name);
    if (write_file(path, b, got) < 0) { free(b); http_err(c, 500, "write"); return; }

    char hex[65];
    sha256_file(path, hex);
    char side[320];
    snprintf(side, sizeof side, "%s.sha256", path);
    write_file(side, hex, 64);

    free(b);
    http_ok(c, "application/json", "{\"ok\":true}", 11);
}

static void api_send(int c)
{
    pthread_mutex_lock(&q_mu);
    queue_t copy = q;
    pthread_mutex_unlock(&q_mu);

    log_line("manual send: %zu entries", copy.n);
    int sent = queue_run(&copy);

    char body[64];
    int n = snprintf(body, sizeof body, "{\"sent\":%d}", sent);
    http_ok(c, "application/json", body, (size_t)n);
}

/* ---------- static + SSE ---------- */

static void serve_static(int c, const char *path)
{
    char file[300];
    if (!strcmp(path, "/") || !strcmp(path, "/index.html"))
        snprintf(file, sizeof file, "%s/index.html", MAREA_WWW);
    else
        snprintf(file, sizeof file, "%s/%s", MAREA_WWW, path + 1);

    void *b; size_t n;
    if (read_file(file, &b, &n) < 0) { http_err(c, 404, "not found"); return; }
    http_ok(c, mime_for(file), b, n);
    free(b);
}

static void serve_sse(int c)
{
    const char *h =
        "HTTP/1.1 200 OK\r\nContent-Type: text/event-stream\r\n"
        "Cache-Control: no-store\r\nConnection: keep-alive\r\n\r\n";
    write(c, h, strlen(h));
    log_subscribe(c);   /* subscriber owns the fd from here */
}

/* ---------- dispatch ---------- */

static void *conn(void *arg)
{
    int c = (int)(intptr_t)arg;
    char method[8], path[512];
    size_t blen;

    if (http_read_request(c, method, sizeof method, path, sizeof path, &blen) < 0) {
        close(c);
        return NULL;
    }

    if (!strcmp(path, "/api/payloads") && !strcmp(method, "GET"))      api_list(c);
    else if (!strcmp(path, "/api/payloads/upload") && !strcmp(method, "POST")) api_upload(c, blen);
    else if (!strcmp(path, "/api/queue/send") && !strcmp(method, "POST"))      api_send(c);
    else if (!strcmp(path, "/api/logs"))                               { serve_sse(c); return NULL; }
    else if (!strcmp(method, "GET"))                                   serve_static(c, path);
    else http_err(c, 404, "no route");

    close(c);
    return NULL;
}

int main(void)
{
    jailbreak();
    sceKernelSetProcessName("marea:pldmgr");

    mkdir_p(MAREA_ROOT);
    mkdir_p(MAREA_STAGE);

    if (access(MAREA_QUEUE, R_OK) == 0) queue_load(&q, MAREA_QUEUE);
    else q.n = 0;

    int s = bind_loopback(MAREA_PORT_PLDMGR);
    if (s < 0) { log_line("pldmgr bind failed"); return 1; }
    log_line("pldmgr on 127.0.0.1:%d", MAREA_PORT_PLDMGR);

    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0) continue;
        pthread_t t;
        pthread_create(&t, NULL, conn, (void *)(intptr_t)c);
        pthread_detach(t);
    }
}
