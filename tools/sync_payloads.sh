#!/usr/bin/env bash
# Re-hash payloads and rewrite the queue skeleton. Run after dropping in new ELFs.
set -euo pipefail
cd "$(dirname "$0")/.."

for f in payloads/*.elf; do
  [ -e "$f" ] || continue
  sha256sum "$f" | cut -d' ' -f1 > "$f.sha256"
done

cat > payloads/autoload.txt <<'EOF'
# MAREA boot queue. Order matters: kstuff first, everything else behind it.
kstuff.elf
!3000
shadowmountplus.elf
!500
webkit-autoloader.elf
EOF

echo "payloads re-hashed and queue rewritten"
