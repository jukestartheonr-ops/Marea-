
# Changelog

## [1.0.0] - 2026-12-30

First release. Firmware 14.00 – 14.42.

### Added
- Loopback-only ELF loader with coalesced PT_LOAD mapping and `MAP_POPULATE`.
- Payload manager with a dedicated Payloads tab, drag ordering, per-payload
  delays, enable toggles and SHA-256 gating.
- Offline WebKit autoloader installer, title ID `MREA00001`.
- Parallel stage prefetch with dependency-ordered execution and `P12FD_*` retry.
- Queue runner (`queue.elf`) for zero-input boot handoff.

### Notes
- ElNino is per-boot and does not work above 14.42.
- 14.22 kstuff-ng tables are address-checked only.
