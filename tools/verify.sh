#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

fail=0
say() { printf '%s\n' "$*"; }

# 1. Every payload has a sidecar hash.
for f in payloads/*.elf; do
  [ -e "$f" ] || continue
  [ -f "$f.sha256" ] || { say "missing hash: $f"; fail=1; }
done

# 2. Queue references only files that exist.
while read -r line; do
  case "$line" in ''|\#*|'!'*) continue ;; esac
  [ -f "payloads/$line" ] || { say "queue references missing file: $line"; fail=1; }
done < payloads/autoload.txt

# 3. Offsets table covers every firmware the README claims.
for fw in 14.00 14.10 14.20 14.22 14.23 14.40 14.42; do
  grep -q "'$fw'" frontend/chain/src/offsets.js || { say "offsets missing: $fw"; fail=1; }
done

# 4. Nothing binds 0.0.0.0.
if grep -rq 'INADDR_ANY' src/; then say "found INADDR_ANY"; fail=1; fi

# 5. Version is consistent.
v=$(sed -n 's/.*MAREA_VERSION "\(.*\)"/\1/p' include/marea.h)
grep -q "## \[$v\]" CHANGELOG.md || { say "CHANGELOG missing section for $v"; fail=1; }

# 6. JS parses.
if command -v node >/dev/null; then
  for f in frontend/chain/src/*.js src/web/app.js; do node --check "$f"; done
fi

[ "$fail" -eq 0 ] && say "verify: ok" || { say "verify: FAILED"; exit 1; }
