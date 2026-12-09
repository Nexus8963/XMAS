#!/usr/bin/env python3
"""Embed HLSL shader sources into shaders/hlsl/shaders_hlsl.hpp."""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HLSL_DIR = os.path.join(ROOT, "shaders", "hlsl")

FILES = [
    ("sky_hlsl",        "sky.hlsl"),
    ("scene3d_hlsl",    "scene3d.hlsl"),
    ("scroller2d_hlsl", "scroller2d.hlsl"),
]

lines = [
    "#pragma once",
    "// Auto-generated embedded HLSL sources (from shaders/hlsl/*.hlsl)",
    "",
    "namespace xmas::hlsl {",
    "",
]
for sym, fname in FILES:
    with open(os.path.join(HLSL_DIR, fname), "r", encoding="utf-8") as f:
        src = f.read()
    lines.append(f'inline constexpr const char* {sym} = R"HLSL(\n{src}\n)HLSL";\n')

lines.append("} // namespace xmas::hlsl\n")
out_path = os.path.join(HLSL_DIR, "shaders_hlsl.hpp")
with open(out_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
print(f"Generated {out_path}")
