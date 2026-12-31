# payloads/

Drop the ELFs here, then run `./tools/sync_payloads.sh`.

| File | Source | Required |
| :-- | :-- | :-: |
| `kstuff.elf` | EchoStretch/kstuff-ng, unified build (v1.06) | yes |
| `shadowmountplus.elf` | drakmor/ShadowMountPlus | no |
| `webkit-autoloader.elf` | this project's `wkautoload` | yes, once installed |
| `nanodns.elf` | community | no |
| `ftpsrv.elf` | community | no |

`*.sha256` sidecars are generated, committed, and checked by `queue_run` before
any send. A payload with a mismatched hash is skipped, not sent.
