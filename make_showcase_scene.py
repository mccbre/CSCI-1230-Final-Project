#!/usr/bin/env python3
"""
Takes the team scene (proj6-spaceshipEarth/spaceship_earth.json) and writes a copy that shows
EVERY team feature at once, without touching the original:

  Khadija   depth, shadow mapping, soft shadows -> already there (first directional light =
                                                   moonlight; the trees cast the shadows)
  Ya-Chi    post-processing, bloom, grading     -> bright fireworks to glow
  Bryce     particles, fog, scrolling textures  -> ADDED: 4 firework launchers sized for this
                                                   scene, scrolling water texture on the lagoon
  McCormick instancing, normal mapping,         -> already there (geodesic, lagoon, ~150 plants,
            L-systems, camera path                 camera path around the geodesic)

The scene is copied as-is (including "emissive"), so load it with the merged epcot-final build.

Usage, from the repo root:
    python3 make_showcase_scene.py
    python3 make_showcase_scene.py path/to/spaceship_earth.json

Writes, next to the input scene:
    spaceship_earth_showcase.json
    textures/flow_water.png        (the scrolling texture)
"""
import json
import math
import os
import struct
import sys
import zlib

SRC = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "proj6-spaceshipEarth/spaceship_earth.json")
SCENE_DIR = os.path.dirname(SRC)
OUT = os.path.join(SCENE_DIR, "spaceship_earth_showcase.json")
TEX = os.path.join(SCENE_DIR, "textures", "flow_water.png")
# The scene reader resolves texture paths relative to the folder ABOVE the scene's folder
TEX_REL = os.path.relpath(TEX, os.path.dirname(SCENE_DIR)).replace(os.sep, "/")


# ----------------------------------------------------------------------------- helpers

def mat(diffuse, spec=0.3, shininess=20, amb=0.3):
    return {"ambient": [round(amb * c, 3) for c in diffuse], "diffuse": diffuse,
            "specular": [spec] * 3, "shininess": shininess}


# ----------------------------------------------------------------------------- texture

def write_png(path, w, h, pixel):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        for x in range(w):
            raw.extend(pixel(x, y))
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)

def water_pixel(x, y, n=256):
    # Integer frequencies over 2*pi, so the texture tiles seamlessly while it scrolls
    u, v = 2 * math.pi * x / n, 2 * math.pi * y / n
    streak = 0.5 + 0.5 * math.sin(6 * v + 1.3 * math.sin(2 * u) + 0.7 * math.sin(3 * u + v))
    caust = 0.5 + 0.5 * math.sin(4 * u + 3 * math.sin(2 * v)) * math.sin(5 * v - 2 * math.cos(u))
    t = 0.55 * streak ** 3 + 0.45 * caust ** 4
    return bytes(int(255 * min(1.0, c)) for c in (0.05 + 0.35 * t, 0.22 + 0.55 * t, 0.45 + 0.55 * t))


# ----------------------------------------------------------------------------- scene

with open(SRC) as f:
    scene = json.load(f)
groups = scene.setdefault("groups", [])

# Scene facts (from spaceship_earth.json): geodesic radius 19 centred at y = 23 (top at y = 42),
# legs within ~14 of the origin, lagoon centred at z = 60 (near edge ~z = 36), topiary
# sculpture at z = 32, lamp-less plaza. Camera at z = 82 looking at y = 17.

# Bryce: scrolling water texture on the LAGOON itself (moving water in the lake, as in the
# proposal). Bryce's shader projects textures in world space, so textureU/V = repeats per world
# unit; McCormick's ripple normals still apply on top.
def add_lagoon_texture(obj):
    if isinstance(obj, dict):
        if obj.get("type") == "lagoon":
            obj.update(textureFile=TEX_REL, textureU=0.06, textureV=0.06,
                       blend=0.55, textureScroll=[0.02, 0.05])
            return True
        return any(add_lagoon_texture(v) for v in obj.values())
    if isinstance(obj, list):
        return any(add_lagoon_texture(v) for v in obj)
    return False

if not add_lagoon_texture(groups):
    print("WARNING: no lagoon primitive found; scrolling texture not added")

# Bryce: firework launchers. A rocket rises ~3-4 units before it bursts, so the launchers sit
# on hidden platforms high enough that the bursts frame the top of the sphere (y = 42).
groups.append({"name": "fireworks", "groups": [
    {"translate": [0, 44, -30],  "fireworks": [{"interval": 3.0, "count": 500, "speed": 12, "life": 2.6, "trails": True}]},
    {"translate": [-32, 34, -18], "fireworks": [{"interval": 2.0, "count": 350, "speed": 10, "life": 2.2, "color": [1.0, 0.35, 0.7]}]},
    {"translate": [32, 34, -18],  "fireworks": [{"interval": 2.4, "count": 350, "speed": 10, "life": 2.2, "color": [0.35, 0.7, 1.0]}]},
    {"translate": [0, 22, 62],    "fireworks": [{"interval": 3.6, "count": 400, "speed": 10, "life": 2.4, "color": [1.0, 0.8, 0.3]}]},
]})

os.makedirs(os.path.dirname(TEX), exist_ok=True)
write_png(TEX, 256, 256, water_pixel)
with open(OUT, "w") as f:
    json.dump(scene, f, indent=2)

lights = sum(len(g.get("lights", [])) for g in groups)
print("Wrote", OUT)
print("Wrote", TEX, "(scene refers to it as", TEX_REL + ")")
print(f"Scene lights: {lights}  (max 8 total; fireworks use the remaining {max(0, 8 - lights)} slots)")
print("Recommended: far plane >= 250, shadows 4096 + PCSS, fog exponential ~0.006")