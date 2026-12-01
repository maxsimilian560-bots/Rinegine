#!/usr/bin/env python3
"""Проверка внутренних ссылок docs-html (href/src → существующие файлы).

Usage: python3 scripts/docs_link_check.py [docs-root]
Exit: 0 если битых нет, 1 если есть. Печатает checked=N broken=M.
"""
import os
import re
import sys

root = sys.argv[1] if len(sys.argv) > 1 else "docs-html"
pat = re.compile(r'(?:href|src)\s*=\s*["\']([^"\']+)["\']')
checked = 0
broken = []
for dp, _, fns in os.walk(root):
    for fn in fns:
        if not fn.endswith(".html"):
            continue
        p = os.path.join(dp, fn)
        with open(p, encoding="utf-8") as fh:
            txt = fh.read()
        for m in pat.findall(txt):
            if m.startswith(("http://", "https://", "mailto:", "#", "data:")):
                continue
            target = m.split("#")[0].split("?")[0]
            if not target:
                continue
            checked += 1
            resolved = os.path.normpath(os.path.join(dp, target))
            if not os.path.exists(resolved):
                broken.append(f"{p} -> {m}")
print(f"checked={checked} broken={len(broken)}")
for b in broken:
    print("  BROKEN:", b)
sys.exit(1 if broken else 0)