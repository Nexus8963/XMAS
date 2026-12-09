#!/usr/bin/env python3
"""Compile GLSL shaders to SPIR-V and emit shaders/spv/shaders_spv.hpp."""
import os, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GLSL_DIR = os.path.join(ROOT, "shaders", "glsl")
SPV_DIR  = os.path.join(ROOT, "shaders", "spv")

SHADERS = [
    ("sky_vert",        "sky.vert"),
    ("sky_frag",        "sky.frag"),
    ("scene3d_vert",    "scene3d.vert"),
    ("scene3d_frag",    "scene3d.frag"),
    ("scroller2d_vert", "scroller2d.vert"),
    ("scroller2d_frag", "scroller2d.frag"),
]

def find_compiler():
    candidates = [
        os.path.join(ROOT, ".tools", "rootfs", "usr", "bin", "glslangValidator"),
        "glslangValidator",
        "glslc",
    ]
    for c in candidates:
        if os.path.sep in c:
            if os.path.isfile(c) and os.access(c, os.X_OK):
                return c
        else:
            for p in os.environ.get("PATH", "").split(os.pathsep):
                fp = os.path.join(p, c)
                if os.path.isfile(fp) and os.access(fp, os.X_OK):
                    return fp
    return None

def main():
    compiler = find_compiler()
    if not compiler:
        print("ERROR: Neither glslangValidator nor glslc found.", file=sys.stderr)
        return 1
    os.makedirs(SPV_DIR, exist_ok=True)
    header_lines = [
        "#pragma once",
        "// Auto-generated SPIR-V shader bytecode (from shaders/glsl/*.vert,*.frag)",
        "#include <cstdint>",
        "#include <cstddef>",
        "",
        "namespace xmas::spv {",
        "",
    ]
    for sym, fname in SHADERS:
        src = os.path.join(GLSL_DIR, fname)
        out = os.path.join(SPV_DIR, fname + ".spv")
        if os.path.basename(compiler) == "glslc":
            cmd = [compiler, src, "-o", out]
        else:
            cmd = [compiler, "-V", src, "-o", out]
        res = subprocess.run(cmd, capture_output=True, text=True)
        if res.returncode != 0:
            print(f"Shader compile failed ({fname}):\n{res.stdout}\n{res.stderr}", file=sys.stderr)
            return 1
        with open(out, "rb") as f:
            raw = f.read()
        words = struct.unpack(f"<{len(raw)//4}I", raw)
        header_lines.append(f"inline constexpr uint32_t {sym}[] = {{")
        for i in range(0, len(words), 8):
            chunk = ", ".join(f"0x{w:08x}u" for w in words[i:i+8])
            header_lines.append(f"    {chunk},")
        header_lines.append("};")
        header_lines.append(f"inline constexpr size_t {sym}_size = sizeof({sym});\n")
        print(f"Compiled {fname} -> {len(raw)} bytes")

    header_lines.append("} // namespace xmas::spv\n")
    hdr_path = os.path.join(SPV_DIR, "shaders_spv.hpp")
    with open(hdr_path, "w") as f:
        f.write("\n".join(header_lines))
    print(f"Generated {hdr_path}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
