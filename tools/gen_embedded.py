#!/usr/bin/env python3
"""Pack frontend/chain + queue.elf + autoload.txt into generated_registry.{c,h}."""
import pathlib, sys, zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT_C = ROOT / "src" / "generated_registry.c"
OUT_H = ROOT / "include" / "generated_registry.h"

def collect():
    files = []
    chain = ROOT / "frontend" / "chain"
    for p in sorted(chain.rglob("*")):
        if p.is_file():
            files.append((str(p.relative_to(chain)), p.read_bytes()))
    for extra, name in ((ROOT / "build" / "queue.elf", "queue.elf"),
                        (ROOT / "payloads" / "autoload.txt", "autoload.txt")):
        if extra.exists():
            files.append((name, extra.read_bytes()))
    return files

def main():
    files = collect()
    if not files:
        sys.exit("nothing to embed")

    lines_c = ['#include <stddef.h>', '#include "generated_registry.h"', '']
    table = []
    for name, data in files:
        blob = zlib.compress(data, 9)
        sym = "f_" + "".join(c if c.isalnum() else "_" for c in name)
        lines_c.append(f"static const unsigned char {sym}[] = {{{','.join(str(b) for b in blob)}}};")
        table.append(f'  {{ "{name}", {sym}, {len(blob)}, {len(data)} }}')

    lines_c += ["", "static const emb_file_t FILES[] = {", ",\n".join(table), "};", ""]
    lines_c += [
        f"size_t registry_count(void) {{ return {len(table)}; }}",
        "const emb_file_t *registry_at(size_t i) { return i < registry_count() ? &FILES[i] : NULL; }",
        "const emb_file_t *registry_find(const char *n) {",
        "  for (size_t i = 0; i < registry_count(); i++)",
        '    if (!strcmp(FILES[i].name, n)) return &FILES[i];',
        "  return NULL;",
        "}",
    ]
    OUT_C.write_text("\n".join(lines_c))

    OUT_H.write_text("\n".join([
        "#pragma once", "#include <stddef.h>",
        "typedef struct { const char *name; const unsigned char *data; size_t len, raw; } emb_file_t;",
        "size_t registry_count(void);",
        "const emb_file_t *registry_at(size_t i);",
        "const emb_file_t *registry_find(const char *name);",
    ]) + "\n")
    print(f"embedded {len(table)} files")

if __name__ == "__main__":
    main()
