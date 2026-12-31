/* marea-wkautoload — offline chain installer.
 *
 * Serves the embedded chain page on 127.0.0.1:18183, waits for the browser to
 * cache it, writes the app stub, registers MREA00001, then exits.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include <ps5/kernel.h>
#include <ps5/jbc.h>
#include <ps5/payload.h>
#include <ps5/appinstutil.h>

#include "common.h"
#include "generated_registry.h"   /* built by tools/gen_embedded.py */

static volatile int installed;

static void serve_file(int c, const char *rel)
{
    const emb_file_t *f = registry_find(rel);
    if (!f) { http_err(c, 404, "not found"); return; }
    http_ok(c, mime_for(rel), (const char *)f->data, f->len);
}

static void do_install(void)
{
    mkdir_p(MAREA_WWW);
    mkdir_p(MAREA_STAGE);

    for (size_t i = 0; i < registry_count(); i++) {
        const emb_file_t *f = &registry_at(i);
        char path[300];
        snprintf(path, sizeof path, "%s/%s", MAREA_WWW, f->name);
        mkdir_p(path);
        char *sl = strrchr(path, '/');
        if (sl) { *sl = 0; mkdir_p(path); *sl = '/'; }
        write_file(path, f->data, f->len);
    }

    /* the queue the chain hands off to */
    const emb_file_t *qelf = registry_find("queue.elf");
    if (qelf) write_file(MAREA_ROOT "/queue.elf", qelf->data, qelf->len);

    if (access(MAREA_QUEUE, R_OK) != 0) {
        const emb_file_t *q = registry_find("autoload.txt");
        if (q) write_file(MAREA_QUEUE, q->data, q->len);
    }

    sceAppInstUtilAppInstallTitleDir(MAREA_TITLE_ID, MAREA_WWW, NULL);
    log_line("registered %s", MAREA_TITLE_ID);
    installed = 1;
}

static void *conn(void *arg)
{
    int c = (int)(intptr_t)arg;
    char method[8], path[512];
    size_t blen;

    if (http_read_request(c, method, sizeof method, path, sizeof path, &blen) < 0) {
        close(c); return NULL;
    }

    if (!strcmp(path, "/install")) { do_install(); http_ok(c, "text/plain", "ok\n", 3); }
    else if (!strcmp(path, "/"))    serve_file(c, "index.html");
    else                            serve_file(c, path + 1);

    close(c);
    return NULL;
}

int main(void)
{
    jailbreak();
    sceKernelSetProcessName("marea:wk");

    int s = bind_loopback(MAREA_PORT_WK);
    if (s < 0) { log_line("wk bind failed"); return 1; }
    log_line("installer on 127.0.0.1:%d", MAREA_PORT_WK);

    /* warm the cache: the browser is pointed here by the caller */
    sleep(20);

    for (;;) {
        int c = accept(s, NULL, NULL);
        if (c < 0) continue;
        pthread_t t;
        pthread_create(&t, NULL, conn, (void *)(intptr_t)c);
        pthread_detach(t);
        if (installed && access(MAREA_WWW "/index.html", R_OK) == 0) {
            sleep(2);
            break;
        }
    }
    log_line("installer exiting");
    return 0;
}
