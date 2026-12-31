/* queue.elf — run autoload.txt once and exit. This is what the chain hands off to. */
#include <stdio.h>
#include <unistd.h>
#include <ps5/jbc.h>
#include "common.h"
#include "autoload.h"

int main(void)
{
    jailbreak();
    sceKernelSetProcessName("marea:queue");
    mkdir_p(MAREA_ROOT);

    const char *file = queue_find();
    if (!file) {
        log_line("no queue file, starting pldmgr");
        return 0;
    }

    queue_t q;
    if (queue_load(&q, file) < 0) { log_line("queue parse failed"); return 1; }

    log_line("queue %s: %zu entries", file, q.n);
    int sent = queue_run(&q);
    log_line("queue done, %d sent", sent);

    if (sent == 0) log_line("nothing sent, pldmgr should be started by the host");
    return 0;
}
