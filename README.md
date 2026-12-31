# MAREA

Kernel chain and payload suite for PlayStation 5 firmware **14.42** (14.00 – 14.42).
Tide, from the warm current it rides: ElNino.

MAREA wraps the ElNino WebKit/kernel chain in an offline homescreen app, hands
kernel R/W to its own loopback-only ELF loader, and manages everything after that
from a payload manager with a dedicated **Payloads** tab.

- **Offline.** Page, stages and payloads are cached on console. No DNS, no third-party host.
- **Local only.** The loader binds `127.0.0.1:9021`. Nothing off-box can inject.
- **Fast.** Stages prefetch in parallel and execute in dependency order; the loader is
  already listening when `krw` returns, so the handoff costs one local socket write.
- **Ordered.** Payloads are staged, SHA-256 gated, and sent in a fixed order you control.

## Supported firmware

| Firmware | Chain | Notes |
| :-: | :-: | :-- |
| 14.42 | supported | primary target |
| 14.40 | supported | |
| 14.23 | supported | |
| 14.22 | supported | kstuff-ng tables address-checked, not hardware-verified |
| 14.20 | supported | |
| 14.10 | supported | best-tested |
| 14.00 | supported | best-tested |

Does **not** work above 14.42. ElNino is per-boot: it clears on shutdown or restart and
survives Rest Mode.

## Components

| Binary | Port | Role |
| :-- | :-: | :-- |
| `elfldr.elf` | 9021 | loopback payload host, coalesced mapping, pre-faulted pages |
| `pldmgr.elf` | 8084 | payload manager daemon + web UI, Payloads tab |
| `queue.elf` | — | runs `autoload.txt` and exits, used for the boot handoff |
| `webkit-autoloader.elf` | 18183 | installer: caches the chain page, writes `MREA00001` |

## Quick start

1. On the PS5, open **Settings → User's Guide** with DNS pointed at an ElNino host
   (`45.56.67.85`, secondary empty) and let the chain finish once.
2. Load `webkit-autoloader.elf` from Payload Manager.
3. Reboot once, then launch **MAREA** from the homescreen.

Full detail in [docs/INSTALL.md](docs/INSTALL.md). Architecture in
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Build in [docs/BUILD.md](docs/BUILD.md).

## Credits

BreadJS, Ascend, GK1899 (ElNino) and contributors; itsPLK (autoloader pattern,
Payload Manager); EchoStretch, sleirsgoevy, drakmor (kstuff-ng); Drakmor
(ShadowMountPlus); john-tornblom (SDK, elfldr). Full list in [CREDITS.md](CREDITS.md).

## License

GPL-3.0. Third-party MIT portions in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
