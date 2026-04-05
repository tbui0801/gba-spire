#!/usr/bin/env python3
"""Generate 256x256 4-bit BMP background tiles for GBA Spire."""

import struct
import os
import math

GRAPHICS_DIR = os.path.join(os.path.dirname(__file__), "graphics")

def write_bmp_4bit(filename, width, height, palette_rgb, pixels):
    num_colors = 16
    row_bytes = (width + 1) // 2
    row_padding = (4 - row_bytes % 4) % 4
    padded_row = row_bytes + row_padding
    pixel_data_size = padded_row * height
    offset = 14 + 40 + num_colors * 4
    file_size = offset + pixel_data_size

    with open(filename, 'wb') as f:
        f.write(b'BM')
        f.write(struct.pack('<I', file_size))
        f.write(struct.pack('<HH', 0, 0))
        f.write(struct.pack('<I', offset))
        f.write(struct.pack('<I', 40))
        f.write(struct.pack('<i', width))
        f.write(struct.pack('<i', height))
        f.write(struct.pack('<HH', 1, 4))
        f.write(struct.pack('<I', 0))
        f.write(struct.pack('<I', pixel_data_size))
        f.write(struct.pack('<i', 0))
        f.write(struct.pack('<i', 0))
        f.write(struct.pack('<I', num_colors))
        f.write(struct.pack('<I', 0))
        for i in range(num_colors):
            if i < len(palette_rgb):
                r, g, b = palette_rgb[i]
            else:
                r, g, b = 0, 0, 0
            f.write(struct.pack('BBBB', b, g, r, 0))
        for row_idx in range(height - 1, -1, -1):
            row = pixels[row_idx]
            row_data = bytearray()
            for x in range(0, width, 2):
                hi = row[x] & 0xF
                lo = row[x + 1] & 0xF if x + 1 < width else 0
                row_data.append((hi << 4) | lo)
            row_data += b'\x00' * row_padding
            f.write(row_data)

def make_grid(w, h, fill=0):
    return [[fill] * w for _ in range(h)]

# ============================================================
# TITLE BACKGROUND - Dark spire/tower silhouette
# ============================================================
def gen_title_bg():
    W, H = 256, 256
    pal = [
        (0, 0, 0),       # 0: black
        (8, 6, 20),      # 1: very dark purple
        (16, 12, 32),    # 2: dark purple
        (24, 18, 44),    # 3: medium dark purple
        (32, 24, 56),    # 4: purple
        (48, 36, 72),    # 5: lighter purple
        (64, 48, 88),    # 6: light purple
        (20, 15, 30),    # 7: dark bg variant
        (180, 40, 40),   # 8: red accent
        (220, 160, 40),  # 9: gold
        (255, 200, 80),  # 10: bright gold
        (100, 80, 120),  # 11: muted purple
        (40, 30, 50),    # 12: shadow
        (60, 50, 80),    # 13: mid tone
        (140, 100, 160), # 14: highlight
        (200, 180, 220), # 15: bright highlight
    ]

    px = make_grid(W, H, 1)

    # Gradient sky
    for y in range(H):
        t = y / H
        if t < 0.3:
            c = 0
        elif t < 0.5:
            c = 1
        elif t < 0.7:
            c = 2
        else:
            c = 3
        for x in range(W):
            px[y][x] = c

    # Stars in upper portion
    import random
    random.seed(42)
    for _ in range(80):
        sx = random.randint(0, W-1)
        sy = random.randint(0, int(H*0.5))
        px[sy][sx] = 15 if random.random() > 0.5 else 14

    # Spire silhouette (center tower)
    tower_cx = 128
    for y in range(40, H):
        # Tower gets wider toward bottom
        progress = (y - 40) / (H - 40)
        half_w = int(8 + progress * 30)
        for x in range(tower_cx - half_w, tower_cx + half_w):
            if 0 <= x < W:
                px[y][x] = 0

    # Tower top (pointed)
    for y in range(20, 40):
        progress = (y - 20) / 20
        half_w = int(progress * 8)
        for x in range(tower_cx - half_w, tower_cx + half_w):
            if 0 <= x < W:
                px[y][x] = 0

    # Tower windows (glowing)
    for wy in range(60, H - 20, 30):
        for wx_off in [-6, 6]:
            wx = tower_cx + wx_off
            for dy in range(-2, 3):
                for dx in range(-1, 2):
                    if 0 <= wy+dy < H and 0 <= wx+dx < W:
                        px[wy+dy][wx+dx] = 8 if abs(dy) < 2 else 9

    # Mountain silhouettes at bottom
    for x in range(W):
        # Left mountain
        mh1 = int(180 + 30 * math.sin(x * 0.02) + 15 * math.sin(x * 0.05))
        # Right mountain
        mh2 = int(200 + 20 * math.sin(x * 0.03 + 2))
        mh = min(mh1, mh2)
        for y in range(mh, H):
            if px[y][x] != 0:  # don't overwrite tower
                px[y][x] = 12 if y < mh + 5 else 7

    filepath = os.path.join(GRAPHICS_DIR, "bg_title.bmp")
    write_bmp_4bit(filepath, W, H, pal, px)
    with open(os.path.join(GRAPHICS_DIR, "bg_title.json"), 'w') as f:
        f.write('{"type": "regular_bg"}\n')
    print("  Created bg_title")

# ============================================================
# COMBAT BACKGROUND - Dark dungeon floor/walls
# ============================================================
def gen_combat_bg():
    W, H = 256, 256
    pal = [
        (20, 18, 24),    # 0: dark bg
        (30, 26, 34),    # 1: slightly lighter
        (40, 35, 45),    # 2: mid dark
        (50, 44, 56),    # 3: mid
        (60, 52, 66),    # 4: lighter
        (35, 30, 40),    # 5: variant
        (25, 22, 30),    # 6: dark variant
        (70, 60, 78),    # 7: light accent
        (45, 40, 50),    # 8: stone mid
        (55, 48, 60),    # 9: stone light
        (15, 12, 18),    # 10: very dark
        (80, 70, 90),    # 11: highlight
        (100, 60, 40),   # 12: warm accent (torch)
        (160, 100, 40),  # 13: torch glow
        (200, 140, 60),  # 14: bright torch
        (90, 80, 100),   # 15: brightest stone
    ]

    px = make_grid(W, H, 0)

    import random
    random.seed(99)

    # Stone wall pattern (top half)
    for y in range(0, 100):
        for x in range(W):
            # Brick pattern
            brick_y = y // 16
            offset = 8 if brick_y % 2 else 0
            brick_x = (x + offset) // 24
            # Mortar lines
            is_h_mortar = (y % 16) < 1
            is_v_mortar = ((x + offset) % 24) < 1

            if is_h_mortar or is_v_mortar:
                px[y][x] = 10
            else:
                base = 1 + (brick_x + brick_y) % 3
                noise = random.randint(-1, 1)
                px[y][x] = max(0, min(5, base + noise))

    # Floor (bottom portion) - stone tiles
    for y in range(100, H):
        for x in range(W):
            tile_x = x // 32
            tile_y = (y - 100) // 32
            is_edge = (x % 32) < 1 or ((y - 100) % 32) < 1

            if is_edge:
                px[y][x] = 10
            else:
                base = 2 + ((tile_x + tile_y) % 2)
                noise = random.randint(0, 1)
                px[y][x] = base + noise

    # Gradient transition from wall to floor
    for y in range(95, 105):
        for x in range(W):
            t = (y - 95) / 10
            if random.random() > t:
                px[y][x] = max(0, px[y][x] - 1)

    # Torch glow spots (left and right)
    for tx, ty in [(40, 50), (216, 50)]:
        for dy in range(-20, 21):
            for dx in range(-15, 16):
                dist = math.sqrt(dx*dx + dy*dy)
                if dist < 20:
                    nx, ny = tx + dx, ty + dy
                    if 0 <= nx < W and 0 <= ny < H:
                        if dist < 5:
                            px[ny][nx] = 14
                        elif dist < 10:
                            px[ny][nx] = 13
                        elif dist < 15:
                            px[ny][nx] = 12
                        else:
                            px[ny][nx] = max(px[ny][nx], 7)

    filepath = os.path.join(GRAPHICS_DIR, "bg_combat.bmp")
    write_bmp_4bit(filepath, W, H, pal, px)
    with open(os.path.join(GRAPHICS_DIR, "bg_combat.json"), 'w') as f:
        f.write('{"type": "regular_bg"}\n')
    print("  Created bg_combat")

# ============================================================
# MAP BACKGROUND - Parchment/paper look
# ============================================================
def gen_map_bg():
    W, H = 256, 256
    pal = [
        (180, 160, 120), # 0: parchment base
        (170, 150, 110), # 1: slightly darker
        (190, 170, 130), # 2: slightly lighter
        (160, 140, 100), # 3: darker parchment
        (200, 180, 140), # 4: light parchment
        (150, 130, 90),  # 5: dark edge
        (140, 120, 80),  # 6: darker edge
        (120, 100, 70),  # 7: border dark
        (100, 80, 50),   # 8: border darkest
        (210, 190, 150), # 9: highlight
        (80, 60, 40),    # 10: ink/line color
        (60, 45, 30),    # 11: dark ink
        (200, 170, 120), # 12: warm spot
        (185, 165, 125), # 13: mid variant
        (175, 155, 115), # 14: cool variant
        (220, 200, 160), # 15: brightest
    ]

    px = make_grid(W, H, 0)

    import random
    random.seed(77)

    # Base parchment with noise
    for y in range(H):
        for x in range(W):
            base = random.choice([0, 0, 0, 1, 1, 2, 13, 14])
            # Darken edges
            edge_dist = min(x, y, W-1-x, H-1-y)
            if edge_dist < 10:
                base = 5 + min(3, (10 - edge_dist) // 3)
            px[y][x] = base

    # Subtle stain spots
    for _ in range(8):
        cx = random.randint(30, W-30)
        cy = random.randint(30, H-30)
        r = random.randint(15, 35)
        for dy in range(-r, r+1):
            for dx in range(-r, r+1):
                if dx*dx + dy*dy < r*r:
                    nx, ny = cx+dx, cy+dy
                    if 0 <= nx < W and 0 <= ny < H:
                        if random.random() < 0.3:
                            px[ny][nx] = random.choice([3, 5, 1])

    # Dotted path lines (vertical, 3 columns)
    for col in range(3):
        cx = 64 + col * 64
        for y in range(20, H-20):
            if y % 6 < 3:
                for dx in range(-1, 2):
                    if 0 <= cx+dx < W:
                        px[y][cx+dx] = 10

    filepath = os.path.join(GRAPHICS_DIR, "bg_map.bmp")
    write_bmp_4bit(filepath, W, H, pal, px)
    with open(os.path.join(GRAPHICS_DIR, "bg_map.json"), 'w') as f:
        f.write('{"type": "regular_bg"}\n')
    print("  Created bg_map")


print("Generating backgrounds...")
gen_title_bg()
gen_combat_bg()
gen_map_bg()
print("Done!")
