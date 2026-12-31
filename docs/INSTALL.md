---

```markdown
# Install

Firmware **14.00 – 14.42**. Never update past 14.42.

## 1. Block updates

Settings → System → System Software → automatic downloads and installs **off**.
Never sign into PSN while jailbroken.

## 2. First chain run

1. Settings → Network → Settings → Set Up Internet Connection → your connection →
   OPTIONS → Advanced Settings.
2. DNS Settings: Manual. Primary `45.56.67.85` (alt `151.80.59.238`), Secondary `0.0.0.0`.
3. Save, then open Settings → User's Guide.
4. Wait 20–30 s on the homescreen after a cold boot before opening it.
5. Watch the log panel. When the chain finishes, Payload Manager comes up on 8084.

If you get `no-observer-client` or a freeze: full power-cycle, clear browser cookies
and site data, wait 20–30 s, try again. Standby is not enough.

## 3. Install the autoloader

1. Open Payload Manager from the Media tab.
2. Install and launch `webkit-autoloader.elf`.
3. Wait for the cache pass to finish, then **reboot once**.
4. Launch **MAREA** from the homescreen.

## 4. Point DNS at loopback

Once nanoDNS is configured, set Primary DNS `127.0.0.1`, Secondary `0.0.0.0`. Sony
stays blocked on cold boot and local tools keep working.

## 5. Queue

`autoload.txt` lives at `/data/marea/autoload.txt` or `usb0-7/marea/autoload.txt`.
The Payloads tab edits it. Default order is kstuff → 3000 ms → ShadowMount+ → 500 ms
→ autoloader.

## Known friction

- 14.22 kstuff-ng tables are address-checked only.
- ShadowMount fakelib conflicts with standalone BackPork. Run one.
- The first `fontranges` attempt fails sometimes on Slim and Pro. That's the chain.
