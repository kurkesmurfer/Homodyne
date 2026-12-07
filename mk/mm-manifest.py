#!/usr/bin/env python3
"""Generate metamodule/plugin.json from the root plugin.json.

usage: mm-manifest.py <root plugin.json> <out plugin.json> [module slug ...]
With module slugs, only those modules are kept (MetaModule subset); without,
all modules are kept. Everything else, the version included, is copied, so
MetaModule never carries a version of its own.
"""
import json
import sys

src, dst, keep = sys.argv[1], sys.argv[2], sys.argv[3:]
with open(src) as f:
    manifest = json.load(f)
if keep:
    known = {m["slug"] for m in manifest.get("modules", [])}
    missing = [k for k in keep if k not in known]
    if missing:
        sys.exit("mm-manifest: not in %s: %s" % (src, " ".join(missing)))
    manifest["modules"] = [m for m in manifest["modules"] if m["slug"] in keep]
text = json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"
try:
    with open(dst) as f:
        if f.read() == text:
            sys.exit(0)
except FileNotFoundError:
    pass
with open(dst, "w") as f:
    f.write(text)
print("mm-manifest: wrote %s (%d modules, version %s)"
      % (dst, len(manifest.get("modules", [])), manifest.get("version")))
