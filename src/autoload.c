#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/sendfile.h>

#include "common.h"
#include "autoload.h"

static const char *usb_roots[] = {
    "/mnt/usb0", "/mnt/usb1", "/mnt/usb2", "/mnt/usb3",
    "/mnt/usb4", "/mnt/usb5", "/mnt/usb6", "/mnt/usb7",
    "/mnt/ext0", "/mnt/ext1",
};

const char *queue_find(void)
{
    static char hit[300];
    for (size_t i = 0; i < sizeof usb_roots / sizeof *usb_roots; i++) {
        snprintf(hit, sizeof hit, "%s/marea/autoload.txt", usb_roots[i]);
        if (access(hit, R_OK) == 0) return hit;
    }
    if (access(MAREA_QUEUE, R_OK) == 0) return MAREA_QUEUE;
    return NULL;
}

int queue_load(queue_t *q, const char *file)
{
    FILE *f = fopen(file, "r");
    if (!f) return -1;
    q->n = 0;

    char dir[300];
    snprintf(dir, sizeof dir, "%s", file);
    char *sl = strrchr(dir, '/');
    if (sl) *sl = 0; else dir[0] = 0;

    char line[300];
    while (fgets(line, sizeof line, f) && q->n < MAREA_MAX_QUEUE) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        char *e = s + strlen(s);
        while (e > s && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' ')) *--e = 0;
        if (!*s || *s == '#' || *s == '@') continue;   /* @sync is implied */

        q_entry_t *ent = &q->v[q->n];
        if (*s == '!') {
            ent->kind = Q_WAIT;
            ent->ms   = (unsigned)strtoul(s + 1, NULL, 10);
            if (ent->ms) q->n++;
            continue;
        }
        if (s[0] == '/' ) snprintf(ent->path, sizeof ent->path, "%s", s);
        else               snprintf(ent->path, sizeof ent->path, "%s/%s", dir, s);
        snprintf(ent->base, sizeof ent->base, "%s", base_name(ent->path));
        ent->kind = Q_PAYLOAD;
        q->n++;
    }
    fclose(f);
    return 0;
}

static int connect_loader(void)
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return -1;

    struct sockaddr_in a = {0};
    a.sin_family      = AF_INET;
    a.sin_port        = htons(MAREA_PORT_ELFLDR);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    /* 3 s worst case, 10 ms steps: fast when the loader is already up */
    for (int i = 0; i < 300; i++) {
        if (connect(s, (struct sockaddr *)&a, sizeof a) == 0) return s;
        usleep(10000);
    }
    close(s);
    return -1;
}

int queue_run(const queue_t *q)
{
    int sent = 0;

    for (size_t i = 0; i < q->n; i++) {
        const q_entry_t *e = &q->v[i];

        if (e->kind == Q_WAIT) { usleep(e->ms * 1000); continue; }

        if (access(e->path, R_OK) != 0) {
            log_line("skip %s: missing", e->base);
            continue;
        }
        if (sha256_verify(e->path) != 0) {
            log_line("skip %s: hash mismatch", e->base);
            continue;
        }

        int fd = open(e->path, O_RDONLY);
        if (fd < 0) { log_line("skip %s: open", e->base); continue; }

        int s = connect_loader();
        if (s < 0) { log_line("loader unreachable at %s", e->base); close(fd); break; }

        char req[400];
        int n = snprintf(req, sizeof req,
            "GET /?uri=file:%s HTTP/1.1\r\nHost: 127.0.0.1\r\n"
            "Connection: keep-alive\r\n\r\n", e->path);
        write(s, req, n);

        char resp[128];
        if (read(s, resp, sizeof resp) > 0 && strstr(resp, "200")) {
            log_line("sent %s", e->base);
            sent++;
        } else {
            log_line("failed %s", e->base);
        }

        close(s);
        close(fd);
    }
    return sent;
}
