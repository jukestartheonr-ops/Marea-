#pragma once

#include <stdint.h>
#include <stddef.h>

#define MAREA_VERSION      "1.0.0"
#define MAREA_TITLE_ID     "MREA00001"
#define MAREA_APP_NAME     "MAREA"

#define MAREA_ROOT         "/data/marea"
#define MAREA_WWW          MAREA_ROOT "/www"
#define MAREA_STAGE        MAREA_ROOT "/payloads"
#define MAREA_QUEUE        MAREA_ROOT "/autoload.txt"
#define MAREA_LOG          MAREA_ROOT "/marea.log"

#define MAREA_PORT_ELFLDR  9021
#define MAREA_PORT_PLDMGR  8084
#define MAREA_PORT_WK      18183

#define MAREA_MAX_IMAGE    (96u << 20)
#define MAREA_MAX_QUEUE    256

#define LOG_RING_SLOTS     512
#define LOG_LINE_MAX       256
