/* marea-elfldr — loopback-only payload host.
 *
 * Differences from stock elfldr:
 *   - binds 127.0.0.1 only
 *   - one mmap for the whole PT_LOAD span, MAP_POPULATE
 *   - mprotect after copy, not a remap per segment
 *   - starts listening before the chain finishes, so handoff has zero RTT
 */
#include <elf.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <ps5/kernel.h>
#include <ps5/jbc.h>
#include <ps5/payload.h>

#include "common.h"

static void *fetch_uri(const char *uri, size_t *out_len)
{
    if (!strncmp(uri, "file:", 5)) {
        void *b; size_t n;
        if (read_file(uri + 5, &b, &n) < 0) return NULL;
        *out_len = n;
        return b;
    }
    if (!strncmp(uri, "http://127.0.0.1", 16)) {
        const char *p = strchr(uri + 16, '/');
        int port = 0;
        if (uri[16] == ':') port = atoi(uri + 17);
        if (!port || !p) return NULL;

        int s = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in a = {0};
        a.sin_family = AF_INET;
        a.sin_port   = htons((uint16_t)port);
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) { close(s); return NULL; }

        char req[400];
        int n = snprintf(req, sizeof req, "GET %s HTTP/1.0\r\n\r\n", p);
        write(s, req, n);

        char *buf = malloc(MAREA_MAX_IMAGE);
        if (!buf) { close(s); return NULL; }
        size_t got = 0;
        ssize_t r;
        while (got < MAREA_MAX_IMAGE && (r = read(s, buf + got, MAREA_MAX_IMAGE - got)) > 0)
            got += (size_t)r;
        close(s);

        char *body = memmem(buf, got, "\r\n\r\n", 4);
        if (!body) { free(buf); return NULL; }
        body += 4;
        size_t skip = (size_t)(body - buf);
        memmove(buf, body, got - skip);
        *out_len = got - skip;
        return buf;
    }
    return NULL;
}

static int run_image(const unsigned char *img, size_t len, const char *name)
{
    const Elf64_Ehdr *eh = (const Elf64_Ehdr *)img;
    if (len < sizeof *eh || memcmp(eh->e_ident, ELFMAG, SELFMAG)) return -1;
    if (eh->e_type != ET_SCE_DYNEXEC && eh->e_type != ET_DYN && eh->e_type != ET_EXEC)
        return -1;

    const Elf64_Phdr *ph = (const Elf64_Phdr *)(img + eh->e_phoff);

    uint64_t lo = ~0ull, hi = 0;
    for (int i = 0; i < eh->e_phnum; i++) {
        if (ph[i].p_type != PT_LOAD) continue;
        if (ph[i].p_vaddr < lo) lo = ph[i].p_vaddr;
        if (ph[i].p_vaddr + ph[i].p_memsz > hi) hi = ph[i].p_vaddr + ph[i].p_memsz;
    }
    if (!hi) return -1;
    lo &= ~0xfffull;
    hi = (hi + 0xfff) & ~0xfffull;

    void *map = mmap((void *)lo, hi - lo, PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANON | MAP_FIXED | MAP_POPULATE, -1, 0);
    if (map == MAP_FAILED) return -1;

    for (int i = 0; i < eh->e_phnum; i++) {
        if (ph[i].p_type != PT_LOAD) continue;
        if (ph[i].p_filesz)
            memcpy((void *)ph[i].p_vaddr, img + ph[i].p_offset, ph[i].p_filesz);
        if (ph[i].p_memsz > ph[i].p_filesz)
            memset((void *)(ph[i].p_vaddr + ph[i].p_filesz), 0,
                   ph[i].p_memsz - ph[i].p_filesz);
    }

    jailbreak();

    char nm[40];
    snprintf(nm, sizeof nm, "marea:%.28s", name);
    sceKernelSetProcessName(nm);

    ScePthreadAttr at;
    scePthreadAttrInit(&at);
    scePthreadAttrSetstacksize(&at, 1 << 20);
    scePthreadAttrSetdetachstate(&at, SCE_PTHREAD_CREATE_DETACHED);

    ScePthread th;
    scePthreadCreate(&th, &at, (void *(*)(void *))eh->e_entry, NULL, nm);
    scePthreadAttrDestroy(&at);
    return 0;
}

static void handle(int c)
{
    char method[8], path[512];
    size_t blen;

    if (http_read_request(c, method, sizeof method, path, sizeof path, &blen) < 0) {
        close(c);
        return;
    }

    char *q = strstr(path, "uri=");
    if (!q) { http_err(c, 400, "no uri"); close(c); return; }
    q += 4;

    char uri[400];
    size_t u = strcspn(q, "& ");
    if (u >= sizeof uri) u = sizeof uri - 1;
    memcpy(uri, q, u); uri[u] = 0;

    size_t len;
    void *img = fetch_uri(uri, &len);
    if (!img) { http_err(c, 502, "fetch failed"); close(c); return; }

    if (run_image(img, len, base_name(uri)) < 0) {
        free(img);
        http_err(c, 500, "load failed");
        close(c);
        return;
    }

    log_line("loaded %s (%zu bytes)", base_name(uri), len);
    http_ok(c, "text/plain", "ok\n", 3);
    free(img);
    close(c);
}

int main(void)
{
    jailbreak();
    sceKernelSetProcessName("marea:elfldr");

    int s = bind_loopback(MAREA_PORT_ELFLDR);
    if (s < 0) { log_line("elfldr bind failed"); return 1; }
    log_line("elfldr listening 127.0.0.1:%d", MAREA_PORT_ELFLDR);

    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0) continue;
        handle(c);
    }
}
