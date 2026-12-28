#!/usr/bin/env python3
"""Inline scripts and drawings into the page: pack.py <page> <output> NAME=<file>... fills each /*NAME*/."""
import sys
from pathlib import Path

page, out = map(Path, sys.argv[1:3])
html = page.read_text(encoding="utf-8")
parts = dict(arg.split("=", 1) for arg in sys.argv[3:])
for name in parts:
    if html.count(f"/*{name}*/") != 1:
        raise SystemExit(f"{page}: expected exactly one /*{name}*/")
for name, script in parts.items():
    code = Path(script).read_text(encoding="utf-8").replace("</script", "<\\/script")
    html = html.replace(f"/*{name}*/", code)
out.write_text(html, encoding="utf-8")
