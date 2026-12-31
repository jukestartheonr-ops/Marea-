# Contributing

## Branches
`main` is release-only. Work on `feat/*` or `fix/*` and open a PR. PRs never publish.

## Before opening a PR
- `make test` passes.
- Firmware range in the description, plus console model (Launch / Slim / Pro).
- If the change touches the chain, say which stages you re-ran and how many attempts.

## Commit style
`component: what changed` — e.g. `elfldr: coalesce PT_LOAD span`.

## Reporting bugs
Use the issue template. Include release tag, firmware, console model, payload order,
and the log from `Payloads → Logs`. Without a firmware and tag the report can't be actioned.
