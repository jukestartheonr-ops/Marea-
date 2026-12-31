#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <ps5/kernel.h>
#include <ps5/jbc.h>

#include "common.h"
#include "sha256.h"

/* ---- log ring + SSE subscribers ---- */

static char  ring[LOG_RING_SLOTS][LOG_LINE_MAX];
static int   ring_head;
static int   subs[16];
static int   nsubs;
static pthread_mutex_t log_mu = PTHREAD_MUTEX_INITIALIZER;

void log_line(const char *fmt, ...)
{
    char line[LOG_LINE_MAX];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);

    pthread_mutex_lock(&log_mu);

    snprintf(ring[ring_head % LOG_RING_SLOTS], LOG_LINE_MAX, "%s", line);
    ring_head++;

    char ev[LOG_LINE_MAX + 8];
    int n = snprintf(ev, sizeof ev, "data: %s\n\n", line);
    for (int i = 0; i < nsubs; i++) {
        if (write(subs[i], ev, n) < 0) {
            close(subs[i]);
            subs[i--] = subs[--nsubs];
        }
    }

    pthread_mutex_unlock(&log_mu);
}

void log_subscribe(int fd)
{
    pthread_mutex_lock(&log_mu);
    if (nsubs < 16) subs[nsubs++] = fd;
    /* replay the ring so a late subscriber still sees the boot */
    for (int i = 0; i < LOG_RING_SLOTS; i++) {
        const char *l = ring[(ring_head + i) % LOG_RING_SLOTS];
        if (!l[0]) continue;
        char ev[LOG_LINE_MAX + 8];
        int n = snprintf(ev, sizeof ev, "data: %s\n\n", l);
        if (write(fd, ev, n) < 0) break;
    }
    pthread_mutex_unlock(&log_mu);
}

void log_unsubscribe(int fd) { /* closed by log_line on write error */ }

/* ---- sockets ---- */

int bind_loopback(uint16_t port)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;

    int one = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);

    struct sockaddr_in a = {0};
    a.sin_family      = AF_INET;
    a.sin_port        = htons(port);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   /* never 0.0.0.0 */

    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0 ||
        listen(s, 32) < 0) {
        close(s);
        return -1;
    }
    return s;
}

void http_ok(int fd, const char *ctype, const char *body, size_t len)
{
    char h[256];
    int n = snprintf(h, sizeof h,
        "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
        "Cache-Control: no-store\r\nConnection: keep-alive\r\n\r\n", ctype, len);
    if (write(fd, h, n) < 0) return;
    if (len) { if (write(fd, body, len) < 0) return; }
}

void http_err(int fd, int code, const char *msg)
{
    char h[256];
    int n = snprintf(h, sizeof h,
        "HTTP/1.1 %d %s\r\nContent-Type: text/plain\r\nContent-Length: %zu\r\n"
        "Connection: keep-alive\r\n\r\n", code, msg, strlen(msg));
    if (write(fd, h, n) < 0) return;
    if (write(fd, msg, strlen(msg)) < 0) return;
}

int http_read_request(int fd, char *method, size_t mlen,
                      char *path, size_t plen, size_t *body_len)
{
    char buf[2048];
    ssize_t n = recv(fd, buf, sizeof buf - 1, 0);
    if (n <= 0) return -1;
    buf[n] = 0;

    char *sp1 = strchr(buf, ' ');
    if (!sp1) return -1;
    char *sp2 = strchr(sp1 + 1, ' ');
    if (!sp2) return -1;

    size_t m = (size_t)(sp1 - buf);
    if (m >= mlen) m = mlen - 1;
    memcpy(method, buf, m); method[m] = 0;

    size_t p = (size_t)(sp2 - sp1 - 1);
    if (p >= plen) p = plen - 1;
    memcpy(path, sp1 + 1, p); path[p] = 0;

    *body_len = 0;
    char *cl = strcasestr(buf, "content-length:");
    if (cl) *body_len = (size_t)strtoul(cl + 15, NULL, 10);
    return 0;
}

/* ---- files ---- */

int mkdir_p(const char *path)
{
    char tmp[256];
    snprintf(tmp, sizeof tmp, "%s", path);
    for (char *p = tmp + 1; *p; p++) {
        if (*p != '/') continue;
        *p = 0;
        mkdir(tmp, 0755);
        *p = '/';
    }
    return mkdir(tmp, 0755) == 0 || errno == EEXIST ? 0 : -1;
}

int read_file(const char *path, void **buf, size_t *len)
{
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;

    struct stat st;
    if (fstat(fd, &st) < 0 || st.st_size <= 0) { close(fd); return -1; }

    void *b = malloc((size_t)st.st_size);
    if (!b) { close(fd); return -1; }

    size_t got = 0;
    while (got < (size_t)st.st_size) {
        ssize_t r = read(fd, (char *)b + got, (size_t)st.st_size - got);
        if (r <= 0) break;
        got += (size_t)r;
    }
    close(fd);

    *buf = b;
    *len = got;
    return 0;
}

int write_file(const char *path, const void *buf, size_t len)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (fd < 0) return -1;
    size_t put = 0;
    while (put < len) {
        ssize_t w = write(fd, (const char *)buf + put, len - put);
        if (w <= 0) { close(fd); return -1; }
        put += (size_t)w;
    }
    close(fd);
    return 0;
}

int sha256_file(const char *path, char out_hex[65])
{
    void *b; size_t n;
    if (read_file(path, &b, &n) < 0) return -1;

    sha256_ctx c;
    uint8_t d[32];
    sha256_init(&c);
    sha256_update(&c, b, n);
    sha256_final(&c, d);
    free(b);

    for (int i = 0; i < 32; i++) sprintf(out_hex + i * 2, "%02x", d[i]);
    out_hex[64] = 0;
    return 0;
}

int sha256_verify(const char *path)
{
    char want[128] = {0}, got[65];

    char side[300];
    snprintf(side, sizeof side, "%s.sha256", path);
    int fd = open(side, O_RDONLY);
    if (fd < 0) return 0;              /* no sidecar: allow, note it */
    ssize_t n = read(fd, want, sizeof want - 1);
    close(fd);
    if (n <= 0) return -1;
    want[n] = 0;

    if (sha256_file(path, got) < 0) return -1;

    char *sp = strpbrk(want, " \t\r\n");
    if (sp) *sp = 0;

    return strcasecmp(want, got) == 0 ? 0 : -1;
}

const char *base_name(const char *path)
{
    const char *s = strrchr(path, '/');
    return s ? s + 1 : path;
}

const char *mime_for(const char *path)
{
    const char *e = strrchr(path, '.');
    if (!e) return "application/octet-stream";
    if (!strcmp(e, ".html")) return "text/html; charset=utf-8";
    if (!strcmp(e, ".js"))   return "text/javascript; charset=utf-8";
    if (!strcmp(e, ".css"))  return "text/css; charset=utf-8";
    if (!strcmp(e, ".svg"))  return "image/svg+xml";
    if (!strcmp(e, ".png"))  return "image/png";
    if (!strcmp(e, ".json")) return "application/json";
    return "application/octet-stream";
}
