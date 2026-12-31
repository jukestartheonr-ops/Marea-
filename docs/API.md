# API

Base `http://127.0.0.1:8084`. Loopback only, no auth. JSON in, JSON out.

| Method | Path | Body | Returns |
| :-- | :-- | :-- | :-- |
| GET | `/api/payloads` | — | `{payloads:[{name,size,sha256,order}]}` |
| POST | `/api/payloads/upload?name=` | raw bytes | `{ok:true}` |
| POST | `/api/queue/send` | — | `{sent:n}` |
| POST | `/api/queue/save` | — | `{ok:true}` |
| GET | `/api/logs` | — | `text/event-stream` |

## Notes

- Uploads land in `/data/marea/payloads/`. A `.sha256` sidecar is written beside each
  file; `queue_run` skips anything whose hash doesn't match.
- `/api/logs` replays the ring buffer on subscribe, so a late subscriber still sees
  the boot sequence.
- `queue/send` operates on a copy under lock — a send in flight can't be reordered
  mid-run.

## elfldr (port 9021)
