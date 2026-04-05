#!/usr/bin/env python3
"""Generate unique 32x32 4-bit BMP card sprites for each card in GBA Spire."""

import struct
import os

GRAPHICS_DIR = os.path.join(os.path.dirname(__file__), "graphics")

def write_bmp_4bit(filename, width, height, palette_rgb, pixels):
    """Write a 4-bit indexed BMP. palette_rgb = list of (r,g,b) tuples (16 max).
       pixels = list of rows, each row = list of palette indices."""
    num_colors = 16
    row_bytes = (width + 1) // 2
    row_padding = (4 - row_bytes % 4) % 4
    padded_row = row_bytes + row_padding
    pixel_data_size = padded_row * height
    offset = 14 + 40 + num_colors * 4
    file_size = offset + pixel_data_size

    with open(filename, 'wb') as f:
        # BMP header
        f.write(b'BM')
        f.write(struct.pack('<I', file_size))
        f.write(struct.pack('<HH', 0, 0))
        f.write(struct.pack('<I', offset))
        # DIB header (BITMAPINFOHEADER)
        f.write(struct.pack('<I', 40))
        f.write(struct.pack('<i', width))
        f.write(struct.pack('<i', height))
        f.write(struct.pack('<HH', 1, 4))
        f.write(struct.pack('<I', 0))  # no compression
        f.write(struct.pack('<I', pixel_data_size))
        f.write(struct.pack('<i', 0))
        f.write(struct.pack('<i', 0))
        f.write(struct.pack('<I', num_colors))
        f.write(struct.pack('<I', 0))
        # Palette (BGRA)
        for i in range(num_colors):
            if i < len(palette_rgb):
                r, g, b = palette_rgb[i]
            else:
                r, g, b = 0, 0, 0
            f.write(struct.pack('BBBB', b, g, r, 0))
        # Pixel data (bottom-up)
        for row_idx in range(height - 1, -1, -1):
            row = pixels[row_idx]
            row_data = bytearray()
            for x in range(0, width, 2):
                hi = row[x] & 0xF
                lo = row[x + 1] & 0xF if x + 1 < width else 0
                row_data.append((hi << 4) | lo)
            row_data += b'\x00' * row_padding
            f.write(row_data)

def make_card(w, h):
    """Create blank transparent card."""
    return [[0] * w for _ in range(h)]

def draw_rect(pixels, x1, y1, x2, y2, color):
    for y in range(y1, y2 + 1):
        for x in range(x1, x2 + 1):
            if 0 <= y < len(pixels) and 0 <= x < len(pixels[0]):
                pixels[y][x] = color

def draw_border(pixels, x1, y1, x2, y2, color):
    for x in range(x1, x2 + 1):
        if 0 <= y1 < len(pixels): pixels[y1][x] = color
        if 0 <= y2 < len(pixels): pixels[y2][x] = color
    for y in range(y1, y2 + 1):
        if 0 <= x1 < len(pixels[0]): pixels[y][x1] = color
        if 0 <= x2 < len(pixels[0]): pixels[y][x2] = color

def draw_line(pixels, x1, y1, x2, y2, color):
    dx = abs(x2 - x1)
    dy = abs(y2 - y1)
    sx = 1 if x1 < x2 else -1
    sy = 1 if y1 < y2 else -1
    err = dx - dy
    while True:
        if 0 <= y1 < len(pixels) and 0 <= x1 < len(pixels[0]):
            pixels[y1][x1] = color
        if x1 == x2 and y1 == y2:
            break
        e2 = 2 * err
        if e2 > -dy:
            err -= dy
            x1 += sx
        if e2 < dx:
            err += dx
            y1 += sy

def set_pixel(pixels, x, y, color):
    if 0 <= y < len(pixels) and 0 <= x < len(pixels[0]):
        pixels[y][x] = color

def draw_circle(pixels, cx, cy, r, color):
    for angle_step in range(360):
        import math
        rad = math.radians(angle_step)
        x = int(cx + r * math.cos(rad))
        y = int(cy + r * math.sin(rad))
        set_pixel(pixels, x, y, color)

def draw_filled_circle(pixels, cx, cy, r, color):
    for y in range(cy - r, cy + r + 1):
        for x in range(cx - r, cx + r + 1):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                set_pixel(pixels, x, y, color)

def draw_diamond(pixels, cx, cy, size, color):
    for i in range(size):
        set_pixel(pixels, cx - i, cy - size + i, color)
        set_pixel(pixels, cx + i, cy - size + i, color)
        set_pixel(pixels, cx - i, cy + size - i, color)
        set_pixel(pixels, cx + i, cy + size - i, color)

def draw_triangle(pixels, x1, y1, x2, y2, x3, y3, color):
    draw_line(pixels, x1, y1, x2, y2, color)
    draw_line(pixels, x2, y2, x3, y3, color)
    draw_line(pixels, x3, y3, x1, y1, color)

# ============================================================
# PALETTES
# ============================================================
# Color 0 = transparent (magenta)
TRANS = (255, 0, 255)

# IRONCLAD palette: all red
IRONCLAD_PAL = [
    TRANS,
    (40, 10, 10),    # 1: dark bg
    (180, 30, 30),   # 2: red border
    (220, 60, 60),   # 3: bright red
    (255, 100, 80),  # 4: orange-red highlight
    (140, 20, 20),   # 5: dark red
    (255, 200, 150), # 6: light skin/metal
    (200, 180, 160), # 7: silver
    (255, 255, 200), # 8: bright highlight
    (100, 100, 100), # 9: gray
    (60, 60, 60),    # 10: dark gray
    (180, 140, 60),  # 11: gold
    (120, 80, 40),   # 12: brown
    (80, 160, 80),   # 13: green
    (60, 120, 200),  # 14: blue
    (255, 255, 255), # 15: white
]

# SILENT palette: all green
SILENT_PAL = [
    TRANS,
    (10, 30, 15),    # 1: dark bg
    (30, 140, 50),   # 2: green border
    (50, 180, 70),   # 3: bright green
    (80, 220, 100),  # 4: light green
    (20, 100, 35),   # 5: dark green
    (180, 255, 180), # 6: pale green
    (200, 180, 160), # 7: silver
    (255, 255, 200), # 8: bright highlight
    (100, 100, 100), # 9: gray
    (60, 60, 60),    # 10: dark gray
    (180, 140, 60),  # 11: gold
    (120, 80, 40),   # 12: brown
    (180, 30, 180),  # 13: purple (poison)
    (60, 120, 200),  # 14: blue
    (255, 255, 255), # 15: white
]

# DEFECT palette: all blue
DEFECT_PAL = [
    TRANS,
    (10, 15, 40),    # 1: dark bg
    (30, 60, 180),   # 2: blue border
    (50, 90, 220),   # 3: bright blue
    (80, 140, 255),  # 4: light blue
    (20, 40, 120),   # 5: dark blue
    (180, 200, 255), # 6: pale blue
    (200, 180, 160), # 7: silver
    (255, 255, 200), # 8: bright highlight
    (100, 100, 100), # 9: gray
    (60, 60, 60),    # 10: dark gray
    (180, 140, 60),  # 11: gold
    (120, 80, 40),   # 12: brown
    (200, 60, 200),  # 13: purple/plasma
    (60, 200, 200),  # 14: cyan
    (255, 255, 255), # 15: white
]

# Legacy aliases
ATTACK_PAL = IRONCLAD_PAL
SKILL_PAL = IRONCLAD_PAL
RARE_PAL = IRONCLAD_PAL


def card_base(pixels, pal_type):
    """Draw the card frame. pal_type: 'attack', 'skill', 'rare'"""
    W, H = 32, 32
    # Card background
    draw_rect(pixels, 1, 1, 30, 30, 1)
    # Border
    draw_border(pixels, 0, 0, 31, 31, 2)
    draw_border(pixels, 1, 1, 30, 30, 2)
    # Inner area (lighter)
    draw_rect(pixels, 3, 8, 28, 24, 10)
    # Top banner for cost
    draw_rect(pixels, 3, 2, 10, 7, 5)
    draw_border(pixels, 3, 2, 10, 7, 2)
    # Name banner area
    draw_rect(pixels, 3, 25, 28, 29, 1)


def make_card_sprite(name, pal_type, draw_icon_fn):
    """Generate a complete card sprite."""
    W, H = 32, 32
    pixels = make_card(W, H)

    if pal_type == 'attack':
        pal = ATTACK_PAL
    elif pal_type == 'rare':
        pal = RARE_PAL
    else:
        pal = SKILL_PAL

    card_base(pixels, pal_type)
    draw_icon_fn(pixels)

    filepath = os.path.join(GRAPHICS_DIR, f"card_{name}.bmp")
    write_bmp_4bit(filepath, W, H, pal, pixels)

    jsonpath = os.path.join(GRAPHICS_DIR, f"card_{name}.json")
    with open(jsonpath, 'w') as f:
        f.write('{"type": "sprite", "height": 32}\n')

    print(f"  Created card_{name}")


# ============================================================
# CARD ICON DRAWING FUNCTIONS
# ============================================================

def icon_strike(px):
    """Simple sword - diagonal slash"""
    # Sword blade
    draw_line(px, 10, 20, 22, 8, 7)
    draw_line(px, 11, 20, 23, 8, 15)
    draw_line(px, 12, 20, 24, 8, 7)
    # Crossguard
    draw_line(px, 13, 17, 19, 11, 11)
    # Handle
    draw_line(px, 8, 23, 10, 21, 12)

def icon_defend(px):
    """Shield shape"""
    # Shield body
    for y in range(10, 23):
        half = max(0, 8 - abs(y - 14))
        draw_rect(px, 16 - half, y, 16 + half, y, 3)
    # Shield border
    for y in range(10, 23):
        half = max(0, 8 - abs(y - 14))
        set_pixel(px, 16 - half, y, 2)
        set_pixel(px, 16 + half, y, 2)
    # Shield cross
    draw_line(px, 16, 11, 16, 21, 15)
    draw_line(px, 12, 15, 20, 15, 15)

def icon_bash(px):
    """Mace/hammer"""
    # Handle
    draw_line(px, 12, 22, 18, 12, 12)
    draw_line(px, 13, 22, 19, 12, 12)
    # Hammer head
    draw_rect(px, 16, 9, 24, 14, 9)
    draw_border(px, 16, 9, 24, 14, 7)
    # Impact stars
    set_pixel(px, 26, 10, 8)
    set_pixel(px, 25, 8, 4)
    set_pixel(px, 27, 12, 4)

def icon_cleave(px):
    """Wide sweeping blade"""
    # Arc of blade
    draw_line(px, 6, 18, 16, 10, 7)
    draw_line(px, 16, 10, 26, 18, 7)
    draw_line(px, 7, 17, 16, 9, 15)
    draw_line(px, 16, 9, 25, 17, 15)
    # Handle
    draw_line(px, 14, 18, 18, 22, 12)
    # Slash effects
    set_pixel(px, 5, 16, 4)
    set_pixel(px, 27, 16, 4)

def icon_iron_wave(px):
    """Sword + small shield"""
    # Sword
    draw_line(px, 8, 22, 16, 10, 7)
    draw_line(px, 9, 22, 17, 10, 15)
    # Mini shield
    for y in range(12, 20):
        half = max(0, 4 - abs(y - 15))
        draw_rect(px, 20 - half, y, 20 + half, y, 3)
    draw_line(px, 20, 12, 20, 19, 15)

def icon_pommel_strike(px):
    """Sword with card draw symbol"""
    # Sword
    draw_line(px, 9, 22, 19, 10, 7)
    draw_line(px, 10, 22, 20, 10, 15)
    # Pommel (circle at bottom)
    draw_filled_circle(px, 8, 23, 2, 11)
    # Draw card symbol (small rectangle)
    draw_border(px, 22, 12, 27, 18, 8)
    set_pixel(px, 24, 14, 15)

def icon_twin_strike(px):
    """Two parallel swords"""
    # Sword 1
    draw_line(px, 8, 22, 18, 10, 7)
    draw_line(px, 9, 22, 19, 10, 15)
    # Sword 2
    draw_line(px, 12, 22, 22, 10, 7)
    draw_line(px, 13, 22, 23, 10, 15)
    # X2 indicator
    set_pixel(px, 25, 18, 8)
    set_pixel(px, 26, 19, 8)

def icon_anger(px):
    """Angry fist with fire"""
    # Fist
    draw_rect(px, 11, 14, 20, 21, 6)
    draw_border(px, 11, 14, 20, 21, 5)
    # Fingers
    draw_rect(px, 12, 12, 14, 14, 6)
    draw_rect(px, 16, 12, 18, 14, 6)
    # Fire above
    set_pixel(px, 14, 10, 3)
    set_pixel(px, 15, 9, 4)
    set_pixel(px, 16, 10, 3)
    set_pixel(px, 13, 11, 4)
    set_pixel(px, 17, 11, 4)

def icon_body_slam(px):
    """Body/shoulder charge"""
    # Body shape
    draw_filled_circle(px, 16, 14, 5, 7)
    draw_filled_circle(px, 16, 14, 3, 9)
    # Impact lines
    draw_line(px, 23, 12, 27, 10, 8)
    draw_line(px, 23, 14, 27, 14, 8)
    draw_line(px, 23, 16, 27, 18, 8)
    # Shield icon
    set_pixel(px, 15, 14, 3)
    set_pixel(px, 16, 13, 3)
    set_pixel(px, 17, 14, 3)

def icon_clash(px):
    """Two swords clashing with sparks"""
    # Sword 1 (left to right)
    draw_line(px, 6, 20, 20, 10, 7)
    draw_line(px, 7, 20, 21, 10, 15)
    # Sword 2 (right to left)
    draw_line(px, 26, 20, 12, 10, 7)
    draw_line(px, 25, 20, 11, 10, 15)
    # Sparks at intersection
    set_pixel(px, 16, 14, 8)
    set_pixel(px, 15, 13, 11)
    set_pixel(px, 17, 13, 11)
    set_pixel(px, 16, 12, 8)
    set_pixel(px, 14, 14, 4)
    set_pixel(px, 18, 14, 4)

def icon_armaments(px):
    """Anvil with hammer"""
    # Anvil
    draw_rect(px, 10, 18, 22, 22, 9)
    draw_rect(px, 8, 17, 24, 18, 7)
    # Hammer above
    draw_line(px, 16, 10, 16, 16, 12)
    draw_rect(px, 13, 9, 19, 11, 7)

def icon_shrug_it_off(px):
    """Shield with card draw"""
    # Shield
    for y in range(10, 21):
        half = max(0, 6 - abs(y - 14))
        draw_rect(px, 12 - half, y, 12 + half, y, 3)
    # Card symbol
    draw_border(px, 20, 12, 26, 19, 4)
    draw_line(px, 22, 16, 24, 14, 15)
    set_pixel(px, 23, 15, 15)

def icon_true_grit(px):
    """Shield with X (exhaust)"""
    # Shield
    for y in range(10, 22):
        half = max(0, 7 - abs(y - 14))
        draw_rect(px, 14 - half, y, 14 + half, y, 3)
    draw_line(px, 14, 11, 14, 20, 15)
    draw_line(px, 10, 15, 18, 15, 15)
    # X symbol (exhaust)
    draw_line(px, 22, 12, 27, 17, 13)
    draw_line(px, 27, 12, 22, 17, 13)

def icon_flex(px):
    """Flexing arm/bicep"""
    # Upper arm
    draw_line(px, 10, 20, 14, 14, 6)
    draw_line(px, 11, 20, 15, 14, 6)
    # Forearm (flexed up)
    draw_line(px, 14, 14, 18, 10, 6)
    draw_line(px, 15, 14, 19, 10, 6)
    # Bicep bulge
    draw_filled_circle(px, 16, 13, 3, 6)
    draw_filled_circle(px, 16, 13, 1, 8)
    # Strength arrows
    set_pixel(px, 22, 10, 4)
    set_pixel(px, 23, 9, 4)
    set_pixel(px, 24, 8, 4)

def icon_carnage(px):
    """Big bloody sword"""
    # Large sword
    draw_line(px, 8, 24, 24, 8, 7)
    draw_line(px, 9, 24, 25, 8, 15)
    draw_line(px, 10, 24, 26, 8, 7)
    # Crossguard
    draw_line(px, 12, 20, 20, 12, 11)
    draw_line(px, 13, 20, 21, 12, 11)
    # Blood drops
    set_pixel(px, 20, 10, 3)
    set_pixel(px, 22, 12, 3)
    set_pixel(px, 18, 11, 5)

def icon_uppercut(px):
    """Fist going up with impact"""
    # Fist
    draw_rect(px, 13, 13, 19, 18, 6)
    draw_border(px, 13, 13, 19, 18, 5)
    # Upward motion lines
    draw_line(px, 14, 20, 14, 23, 9)
    draw_line(px, 16, 20, 16, 23, 9)
    draw_line(px, 18, 20, 18, 23, 9)
    # Impact at top
    set_pixel(px, 16, 10, 8)
    set_pixel(px, 14, 11, 4)
    set_pixel(px, 18, 11, 4)
    set_pixel(px, 16, 9, 11)

def icon_hemo_strike(px):
    """Bloody blade with HP cost"""
    # Blade
    draw_line(px, 10, 22, 22, 10, 7)
    draw_line(px, 11, 22, 23, 10, 15)
    # Blood dripping from blade
    set_pixel(px, 14, 19, 3)
    set_pixel(px, 14, 21, 5)
    set_pixel(px, 18, 14, 3)
    set_pixel(px, 18, 16, 5)
    # Heart (HP cost)
    set_pixel(px, 24, 18, 3)
    set_pixel(px, 23, 17, 3)
    set_pixel(px, 25, 17, 3)
    set_pixel(px, 24, 19, 5)

def icon_whirlwind(px):
    """Spinning blades / tornado"""
    # Spiral lines
    draw_circle(px, 16, 15, 7, 7)
    draw_circle(px, 16, 15, 5, 15)
    draw_circle(px, 16, 15, 3, 8)
    # Blade tips
    set_pixel(px, 9, 15, 4)
    set_pixel(px, 23, 15, 4)
    set_pixel(px, 16, 8, 4)
    set_pixel(px, 16, 22, 4)
    # X in center
    set_pixel(px, 16, 15, 11)

def icon_battle_trance(px):
    """Three cards fanned out"""
    # Card 1 (left)
    draw_border(px, 7, 12, 13, 20, 4)
    draw_rect(px, 8, 13, 12, 19, 1)
    # Card 2 (center)
    draw_border(px, 13, 10, 19, 18, 4)
    draw_rect(px, 14, 11, 18, 17, 1)
    # Card 3 (right)
    draw_border(px, 19, 12, 25, 20, 4)
    draw_rect(px, 20, 13, 24, 19, 1)
    # "3" indicator
    set_pixel(px, 16, 14, 15)
    set_pixel(px, 15, 13, 15)
    set_pixel(px, 17, 13, 15)

def icon_flame_barrier(px):
    """Shield with flames"""
    # Shield
    for y in range(12, 22):
        half = max(0, 6 - abs(y - 16))
        draw_rect(px, 16 - half, y, 16 + half, y, 3)
    # Flames on top
    set_pixel(px, 12, 11, 3)
    set_pixel(px, 13, 10, 4)
    set_pixel(px, 14, 9, 3)
    set_pixel(px, 16, 10, 4)
    set_pixel(px, 18, 9, 3)
    set_pixel(px, 19, 10, 4)
    set_pixel(px, 20, 11, 3)
    set_pixel(px, 15, 11, 4)
    set_pixel(px, 17, 11, 4)

def icon_ghostly_armor(px):
    """Ethereal shield / ghost shield"""
    # Shield outline (dashed/ghostly)
    for y in range(10, 22):
        half = max(0, 7 - abs(y - 14))
        if y % 2 == 0:
            set_pixel(px, 16 - half, y, 4)
            set_pixel(px, 16 + half, y, 4)
        else:
            set_pixel(px, 16 - half, y, 3)
            set_pixel(px, 16 + half, y, 3)
    # Inner glow
    draw_filled_circle(px, 16, 15, 3, 1)
    set_pixel(px, 16, 14, 4)
    set_pixel(px, 15, 15, 3)
    set_pixel(px, 17, 15, 3)
    set_pixel(px, 16, 16, 4)

def icon_bludgeon(px):
    """Massive club/mace"""
    # Giant mace head
    draw_filled_circle(px, 18, 12, 5, 9)
    draw_filled_circle(px, 18, 12, 3, 7)
    draw_circle(px, 18, 12, 5, 10)
    # Spikes
    set_pixel(px, 18, 6, 7)
    set_pixel(px, 13, 10, 7)
    set_pixel(px, 23, 10, 7)
    set_pixel(px, 13, 14, 7)
    set_pixel(px, 23, 14, 7)
    # Handle
    draw_line(px, 12, 22, 16, 16, 12)
    draw_line(px, 13, 22, 17, 16, 12)
    # Impact
    set_pixel(px, 25, 9, 8)
    set_pixel(px, 26, 8, 11)

def icon_feed(px):
    """Fangs/bite with heart"""
    # Fangs
    draw_line(px, 10, 10, 10, 16, 15)
    draw_line(px, 11, 10, 11, 14, 15)
    draw_line(px, 20, 10, 20, 16, 15)
    draw_line(px, 21, 10, 21, 14, 15)
    # Mouth arc
    draw_line(px, 10, 10, 16, 12, 5)
    draw_line(px, 16, 12, 22, 10, 5)
    # Heart below (HP gain)
    draw_filled_circle(px, 14, 20, 2, 3)
    draw_filled_circle(px, 18, 20, 2, 3)
    draw_triangle(px, 11, 20, 21, 20, 16, 24, 3)
    # Plus sign
    set_pixel(px, 25, 19, 14)
    set_pixel(px, 25, 20, 14)
    set_pixel(px, 25, 21, 14)
    set_pixel(px, 24, 20, 14)
    set_pixel(px, 26, 20, 14)

def icon_offering(px):
    """Chalice with blood/energy"""
    # Chalice cup
    draw_rect(px, 11, 10, 21, 14, 11)
    draw_border(px, 11, 10, 21, 14, 12)
    # Stem
    draw_line(px, 16, 15, 16, 20, 11)
    # Base
    draw_rect(px, 13, 20, 19, 22, 11)
    draw_border(px, 13, 20, 19, 22, 12)
    # Blood/energy glow inside
    set_pixel(px, 15, 12, 3)
    set_pixel(px, 16, 11, 4)
    set_pixel(px, 17, 12, 3)

def icon_impervious(px):
    """Massive reinforced shield"""
    # Large shield
    for y in range(9, 24):
        half = max(0, 9 - abs(y - 15))
        draw_rect(px, 16 - half, y, 16 + half, y, 3)
    # Border
    for y in range(9, 24):
        half = max(0, 9 - abs(y - 15))
        set_pixel(px, 16 - half, y, 2)
        set_pixel(px, 16 + half, y, 2)
    # Reinforcement cross
    draw_line(px, 16, 10, 16, 22, 15)
    draw_line(px, 10, 15, 22, 15, 15)
    # Corner rivets
    set_pixel(px, 13, 12, 11)
    set_pixel(px, 19, 12, 11)
    set_pixel(px, 13, 18, 11)
    set_pixel(px, 19, 18, 11)


# ============================================================
# GENERATE ALL CARDS
# ============================================================

cards = [
    ("strike",        "attack", icon_strike),
    ("defend",        "skill",  icon_defend),
    ("bash",          "attack", icon_bash),
    ("cleave",        "attack", icon_cleave),
    ("iron_wave",     "attack", icon_iron_wave),
    ("pommel_strike", "attack", icon_pommel_strike),
    ("twin_strike",   "attack", icon_twin_strike),
    ("anger",         "attack", icon_anger),
    ("body_slam",     "attack", icon_body_slam),
    ("clash",         "attack", icon_clash),
    ("armaments",     "skill",  icon_armaments),
    ("shrug_it_off",  "skill",  icon_shrug_it_off),
    ("true_grit",     "skill",  icon_true_grit),
    ("flex",          "skill",  icon_flex),
    ("carnage",       "rare",   icon_carnage),
    ("uppercut",      "rare",   icon_uppercut),
    ("hemo_strike",   "rare",   icon_hemo_strike),
    ("whirlwind",     "rare",   icon_whirlwind),
    ("battle_trance", "skill",  icon_battle_trance),
    ("flame_barrier", "skill",  icon_flame_barrier),
    ("ghostly_armor", "skill",  icon_ghostly_armor),
    ("bludgeon",      "rare",   icon_bludgeon),
    ("feed",          "rare",   icon_feed),
    ("offering",      "rare",   icon_offering),
    ("impervious",    "rare",   icon_impervious),
]

def make_card_sprite_pal(name, palette, draw_icon_fn):
    """Generate a card sprite with an explicit palette."""
    W, H = 32, 32
    pixels = make_card(W, H)
    card_base(pixels, 'attack')  # frame shape is the same
    draw_icon_fn(pixels)
    filepath = os.path.join(GRAPHICS_DIR, f"card_{name}.bmp")
    write_bmp_4bit(filepath, W, H, palette, pixels)
    jsonpath = os.path.join(GRAPHICS_DIR, f"card_{name}.json")
    with open(jsonpath, 'w') as f:
        f.write('{"type": "sprite", "height": 32}\n')
    print(f"  Created card_{name}")


# ============================================================
# SILENT CARD ICONS
# ============================================================

def icon_neutralize(px):
    """Small dagger stab"""
    draw_line(px, 14, 22, 18, 10, 7)
    draw_line(px, 15, 22, 19, 10, 15)
    # Crossguard
    draw_line(px, 15, 16, 19, 16, 9)
    # Poison drip
    set_pixel(px, 20, 12, 13)
    set_pixel(px, 20, 14, 13)

def icon_survivor(px):
    """Figure with shield, discarding"""
    # Shield
    for y in range(12, 20):
        half = max(0, 4 - abs(y - 15))
        draw_rect(px, 12 - half, y, 12 + half, y, 3)
    # Discard arrow
    draw_line(px, 20, 12, 24, 16, 4)
    draw_line(px, 24, 16, 20, 16, 4)
    draw_line(px, 24, 16, 24, 12, 4)

def icon_shiv(px):
    """Tiny throwing knife"""
    draw_line(px, 12, 22, 20, 10, 7)
    draw_line(px, 13, 22, 21, 10, 15)
    set_pixel(px, 22, 9, 8)
    set_pixel(px, 10, 21, 8)

def icon_blade_dance(px):
    """Multiple small blades fanned"""
    for offset in range(-4, 5, 4):
        draw_line(px, 14 + offset, 22, 18 + offset, 10, 7)
        draw_line(px, 15 + offset, 22, 19 + offset, 10, 15)

def icon_dagger_spray(px):
    """Daggers flying outward"""
    draw_line(px, 16, 18, 10, 10, 7)
    draw_line(px, 16, 18, 16, 8, 7)
    draw_line(px, 16, 18, 22, 10, 7)
    set_pixel(px, 10, 10, 15)
    set_pixel(px, 16, 8, 15)
    set_pixel(px, 22, 10, 15)

def icon_poisoned_stab(px):
    """Dagger with poison dripping"""
    draw_line(px, 12, 22, 20, 10, 7)
    draw_line(px, 13, 22, 21, 10, 15)
    set_pixel(px, 18, 12, 13)
    set_pixel(px, 17, 14, 13)
    set_pixel(px, 19, 13, 13)
    draw_filled_circle(px, 18, 16, 2, 13)

def icon_quick_slash(px):
    """Fast diagonal slash with speed lines"""
    draw_line(px, 8, 22, 24, 10, 7)
    draw_line(px, 9, 22, 25, 10, 15)
    # Speed lines
    draw_line(px, 6, 18, 10, 18, 4)
    draw_line(px, 5, 20, 9, 20, 4)

def icon_flying_knee(px):
    """Knee strike going up"""
    # Leg shape
    draw_line(px, 12, 22, 16, 16, 6)
    draw_line(px, 16, 16, 20, 12, 6)
    draw_filled_circle(px, 20, 12, 3, 6)
    # Impact
    set_pixel(px, 22, 10, 8)
    set_pixel(px, 24, 11, 4)

def icon_sucker_punch(px):
    """Fist with debuff symbol"""
    draw_rect(px, 11, 14, 18, 20, 6)
    draw_border(px, 11, 14, 18, 20, 5)
    # Weak symbol
    draw_line(px, 22, 12, 26, 16, 13)
    draw_line(px, 26, 12, 22, 16, 13)

def icon_deflect(px):
    """Angled shield deflecting"""
    for y in range(10, 22):
        half = max(0, 6 - abs(y - 15))
        draw_rect(px, 14 - half, y, 14 + half, y, 3)
    # Deflection sparks
    set_pixel(px, 22, 12, 8)
    set_pixel(px, 23, 14, 4)
    set_pixel(px, 21, 10, 8)

def icon_dodge_and_roll(px):
    """Rolling figure"""
    draw_filled_circle(px, 16, 14, 4, 6)
    # Motion arc
    draw_circle(px, 16, 16, 7, 4)
    # Arrow showing movement
    draw_line(px, 22, 10, 26, 10, 8)
    draw_line(px, 24, 8, 26, 10, 8)
    draw_line(px, 24, 12, 26, 10, 8)

def icon_backflip(px):
    """Acrobatic flip with block"""
    draw_circle(px, 16, 14, 6, 4)
    draw_filled_circle(px, 16, 10, 2, 6)
    # Block symbol
    set_pixel(px, 16, 14, 3)
    set_pixel(px, 15, 15, 3)
    set_pixel(px, 17, 15, 3)
    set_pixel(px, 16, 16, 3)

def icon_deadly_poison(px):
    """Poison bottle"""
    # Bottle body
    draw_rect(px, 13, 14, 19, 22, 13)
    draw_border(px, 13, 14, 19, 22, 5)
    # Bottle neck
    draw_rect(px, 15, 10, 17, 14, 9)
    # Cork
    draw_rect(px, 14, 9, 18, 10, 12)
    # Skull on bottle
    set_pixel(px, 15, 17, 15)
    set_pixel(px, 17, 17, 15)
    set_pixel(px, 16, 19, 15)

def icon_noxious_fumes(px):
    """Poison cloud"""
    draw_filled_circle(px, 14, 16, 4, 13)
    draw_filled_circle(px, 19, 14, 3, 13)
    draw_filled_circle(px, 16, 12, 3, 13)
    # Skull in cloud
    set_pixel(px, 15, 14, 15)
    set_pixel(px, 17, 14, 15)
    set_pixel(px, 16, 16, 15)

def icon_leg_sweep(px):
    """Low sweeping kick"""
    draw_line(px, 8, 18, 24, 18, 6)
    draw_line(px, 8, 19, 24, 19, 6)
    # Impact
    set_pixel(px, 6, 17, 8)
    set_pixel(px, 26, 17, 8)
    # Debuff arrows
    draw_line(px, 14, 12, 14, 8, 4)
    draw_line(px, 18, 12, 18, 8, 4)

def icon_dash(px):
    """Fast movement with attack"""
    # Speed lines
    draw_line(px, 6, 14, 12, 14, 4)
    draw_line(px, 6, 16, 10, 16, 4)
    draw_line(px, 6, 18, 8, 18, 4)
    # Dagger at front
    draw_line(px, 18, 18, 24, 10, 7)
    draw_line(px, 19, 18, 25, 10, 15)
    # Shield
    for y in range(14, 20):
        half = max(0, 2 - abs(y - 17))
        set_pixel(px, 14 + half, y, 3)
        set_pixel(px, 14 - half, y, 3)

def icon_accuracy(px):
    """Crosshair / precision"""
    draw_circle(px, 16, 15, 6, 4)
    draw_circle(px, 16, 15, 3, 3)
    set_pixel(px, 16, 15, 15)
    # Crosshair lines
    draw_line(px, 16, 8, 16, 11, 4)
    draw_line(px, 16, 19, 16, 22, 4)
    draw_line(px, 9, 15, 12, 15, 4)
    draw_line(px, 20, 15, 23, 15, 4)

def icon_footwork(px):
    """Feet with speed boost"""
    # Two footprints
    draw_rect(px, 10, 16, 14, 22, 6)
    draw_rect(px, 18, 14, 22, 20, 6)
    # Speed arrows
    draw_line(px, 10, 12, 14, 8, 4)
    draw_line(px, 18, 10, 22, 6, 4)
    set_pixel(px, 14, 8, 8)
    set_pixel(px, 22, 6, 8)

def icon_adrenaline(px):
    """Lightning bolt / energy surge"""
    draw_line(px, 16, 8, 12, 14, 8)
    draw_line(px, 12, 14, 18, 14, 8)
    draw_line(px, 18, 14, 14, 22, 8)
    draw_line(px, 17, 8, 13, 14, 11)
    draw_line(px, 13, 14, 19, 14, 11)
    draw_line(px, 19, 14, 15, 22, 11)

def icon_die_die_die(px):
    """Triple X / death strike"""
    # Three X marks
    for cx in [10, 16, 22]:
        draw_line(px, cx-3, 11, cx+3, 17, 3)
        draw_line(px, cx+3, 11, cx-3, 17, 3)
    # Blood splatter
    set_pixel(px, 8, 20, 5)
    set_pixel(px, 16, 21, 5)
    set_pixel(px, 24, 20, 5)

def icon_glass_knife(px):
    """Fragile shimmering blade"""
    draw_line(px, 12, 22, 20, 10, 15)
    draw_line(px, 13, 22, 21, 10, 4)
    draw_line(px, 14, 22, 22, 10, 15)
    # Shatter lines
    set_pixel(px, 16, 16, 8)
    set_pixel(px, 18, 14, 8)
    set_pixel(px, 15, 18, 8)
    # Crossguard
    draw_line(px, 13, 18, 17, 18, 11)

def icon_bullet_time(px):
    """Clock with slow effect"""
    draw_circle(px, 16, 15, 7, 4)
    draw_circle(px, 16, 15, 6, 3)
    # Clock hands
    draw_line(px, 16, 15, 16, 10, 15)
    draw_line(px, 16, 15, 20, 13, 15)
    # Center dot
    set_pixel(px, 16, 15, 8)

def icon_phantasmal_killer(px):
    """Ghost with dagger"""
    # Ghost body
    draw_filled_circle(px, 14, 14, 4, 6)
    for y in range(18, 23):
        w = 4 - (y - 18) // 2
        draw_rect(px, 14 - w, y, 14 + w, y, 6)
    # Ghost eyes
    set_pixel(px, 12, 13, 13)
    set_pixel(px, 16, 13, 13)
    # Dagger
    draw_line(px, 20, 18, 24, 10, 7)
    draw_line(px, 21, 18, 25, 10, 15)


# ============================================================
# DEFECT ICON FUNCTIONS
# ============================================================

def icon_zap(px):
    draw_line(px, 16, 10, 13, 15, 8)
    draw_line(px, 13, 15, 18, 15, 8)
    draw_line(px, 18, 15, 14, 22, 8)
    set_pixel(px, 15, 12, 15)
    set_pixel(px, 16, 18, 15)

def icon_dualcast(px):
    draw_filled_circle(px, 12, 15, 3, 3)
    draw_filled_circle(px, 20, 15, 3, 3)
    draw_line(px, 15, 15, 17, 15, 8)
    set_pixel(px, 12, 15, 15)
    set_pixel(px, 20, 15, 15)

def icon_ball_lightning(px):
    draw_filled_circle(px, 16, 15, 5, 4)
    draw_line(px, 14, 12, 12, 10, 8)
    draw_line(px, 18, 12, 20, 10, 8)
    draw_line(px, 14, 18, 12, 20, 8)
    draw_line(px, 18, 18, 20, 20, 8)
    set_pixel(px, 16, 15, 15)

def icon_cold_snap(px):
    draw_filled_circle(px, 16, 15, 4, 14)
    draw_line(px, 16, 10, 16, 8, 6)
    draw_line(px, 12, 12, 10, 10, 6)
    draw_line(px, 20, 12, 22, 10, 6)
    set_pixel(px, 16, 15, 15)

def icon_beam_cell(px):
    draw_rect(px, 12, 12, 20, 20, 3)
    draw_border(px, 12, 12, 20, 20, 4)
    draw_line(px, 16, 10, 16, 12, 8)
    set_pixel(px, 16, 16, 15)

def icon_compile_driver(px):
    draw_rect(px, 11, 11, 21, 19, 5)
    draw_border(px, 11, 11, 21, 19, 3)
    draw_line(px, 13, 14, 15, 16, 15)
    draw_line(px, 15, 16, 13, 18, 15)
    draw_line(px, 17, 14, 19, 16, 15)
    draw_line(px, 19, 16, 17, 18, 15)

def icon_go_for_eyes(px):
    draw_filled_circle(px, 16, 15, 5, 3)
    draw_filled_circle(px, 16, 15, 2, 5)
    set_pixel(px, 16, 15, 15)
    draw_line(px, 10, 15, 22, 15, 4)

def icon_streamline(px):
    draw_line(px, 10, 18, 22, 12, 4)
    draw_line(px, 10, 16, 22, 10, 3)
    draw_line(px, 10, 20, 22, 14, 5)
    set_pixel(px, 22, 12, 15)
    set_pixel(px, 22, 10, 15)

def icon_sweeping_beam(px):
    draw_line(px, 10, 16, 22, 12, 8)
    draw_line(px, 10, 16, 22, 20, 8)
    draw_rect(px, 10, 14, 12, 18, 3)
    set_pixel(px, 22, 12, 15)
    set_pixel(px, 22, 20, 15)

def icon_charge_battery(px):
    draw_rect(px, 13, 10, 19, 22, 3)
    draw_rect(px, 15, 8, 17, 10, 4)
    draw_line(px, 16, 13, 14, 16, 8)
    draw_line(px, 14, 16, 18, 16, 8)
    draw_line(px, 18, 16, 16, 19, 8)

def icon_coolheaded(px):
    draw_filled_circle(px, 16, 15, 5, 14)
    draw_filled_circle(px, 16, 15, 2, 6)
    set_pixel(px, 14, 13, 15)
    set_pixel(px, 18, 13, 15)

def icon_leap(px):
    draw_line(px, 12, 20, 16, 10, 4)
    draw_line(px, 16, 10, 20, 20, 4)
    draw_line(px, 10, 20, 22, 20, 3)
    set_pixel(px, 16, 10, 15)

def icon_stack(px):
    draw_rect(px, 11, 18, 21, 21, 3)
    draw_rect(px, 11, 14, 21, 17, 4)
    draw_rect(px, 11, 10, 21, 13, 6)
    draw_border(px, 11, 10, 21, 21, 5)

def icon_doom_and_gloom(px):
    draw_filled_circle(px, 16, 15, 5, 10)
    draw_filled_circle(px, 16, 15, 3, 5)
    set_pixel(px, 14, 14, 13)
    set_pixel(px, 18, 14, 13)
    draw_line(px, 12, 20, 20, 20, 10)

def icon_rip_and_tear(px):
    draw_line(px, 12, 10, 12, 22, 4)
    draw_line(px, 20, 10, 20, 22, 4)
    draw_line(px, 12, 16, 16, 12, 3)
    draw_line(px, 20, 16, 16, 12, 3)
    set_pixel(px, 12, 10, 15)
    set_pixel(px, 20, 10, 15)

def icon_sunder(px):
    draw_filled_circle(px, 16, 14, 4, 3)
    draw_line(px, 16, 18, 16, 23, 4)
    draw_line(px, 12, 10, 20, 10, 8)
    set_pixel(px, 16, 14, 15)

def icon_defragment(px):
    draw_filled_circle(px, 16, 15, 5, 3)
    draw_line(px, 16, 10, 16, 20, 4)
    draw_line(px, 11, 15, 21, 15, 4)
    set_pixel(px, 16, 15, 15)
    set_pixel(px, 16, 10, 8)
    set_pixel(px, 16, 20, 8)

def icon_capacitor(px):
    draw_rect(px, 11, 12, 21, 20, 5)
    draw_border(px, 11, 12, 21, 20, 3)
    draw_rect(px, 14, 14, 18, 18, 4)
    set_pixel(px, 16, 16, 15)
    draw_rect(px, 15, 10, 17, 12, 4)

def icon_loop(px):
    draw_circle(px, 16, 15, 5, 4)
    draw_line(px, 21, 15, 24, 13, 4)
    draw_line(px, 21, 15, 24, 17, 4)
    set_pixel(px, 16, 10, 15)

def icon_glacier(px):
    draw_line(px, 10, 22, 16, 10, 14)
    draw_line(px, 16, 10, 22, 22, 14)
    draw_line(px, 10, 22, 22, 22, 6)
    draw_rect(px, 14, 14, 18, 18, 6)
    set_pixel(px, 16, 10, 15)

def icon_consume(px):
    draw_filled_circle(px, 16, 15, 5, 3)
    draw_line(px, 12, 11, 20, 19, 15)
    draw_line(px, 20, 11, 12, 19, 15)
    set_pixel(px, 16, 15, 8)

def icon_electrodynamics(px):
    draw_line(px, 14, 9, 11, 15, 8)
    draw_line(px, 11, 15, 16, 15, 8)
    draw_line(px, 16, 15, 12, 23, 8)
    draw_line(px, 20, 9, 17, 15, 8)
    draw_line(px, 17, 15, 22, 15, 8)
    draw_line(px, 22, 15, 18, 23, 8)
    set_pixel(px, 14, 9, 15)
    set_pixel(px, 20, 9, 15)

def icon_thunder_strike(px):
    draw_line(px, 16, 8, 13, 14, 8)
    draw_line(px, 13, 14, 19, 14, 8)
    draw_line(px, 19, 14, 15, 24, 8)
    draw_filled_circle(px, 16, 14, 3, 4)
    set_pixel(px, 16, 14, 15)
    set_pixel(px, 16, 8, 15)
    set_pixel(px, 15, 24, 15)

# ============================================================
# SILENT CARDS
# ============================================================
silent_cards = [
    ("s_neutralize",      icon_neutralize),
    ("s_survivor",        icon_survivor),
    ("s_shiv",            icon_shiv),
    ("s_blade_dance",     icon_blade_dance),
    ("s_dagger_spray",    icon_dagger_spray),
    ("s_poisoned_stab",   icon_poisoned_stab),
    ("s_quick_slash",     icon_quick_slash),
    ("s_flying_knee",     icon_flying_knee),
    ("s_sucker_punch",    icon_sucker_punch),
    ("s_deflect",         icon_deflect),
    ("s_dodge_and_roll",  icon_dodge_and_roll),
    ("s_backflip",        icon_backflip),
    ("s_deadly_poison",   icon_deadly_poison),
    ("s_noxious_fumes",   icon_noxious_fumes),
    ("s_leg_sweep",       icon_leg_sweep),
    ("s_dash",            icon_dash),
    ("s_accuracy",        icon_accuracy),
    ("s_footwork",        icon_footwork),
    ("s_adrenaline",      icon_adrenaline),
    ("s_die_die_die",     icon_die_die_die),
    ("s_glass_knife",     icon_glass_knife),
    ("s_bullet_time",     icon_bullet_time),
    ("s_phantasmal_killer", icon_phantasmal_killer),
]


# ============================================================
# DEFECT CARDS
# ============================================================
defect_cards = [
    ("d_zap",              icon_zap),
    ("d_dualcast",         icon_dualcast),
    ("d_ball_lightning",   icon_ball_lightning),
    ("d_cold_snap",        icon_cold_snap),
    ("d_beam_cell",        icon_beam_cell),
    ("d_compile_driver",   icon_compile_driver),
    ("d_go_for_eyes",      icon_go_for_eyes),
    ("d_streamline",       icon_streamline),
    ("d_sweeping_beam",    icon_sweeping_beam),
    ("d_charge_battery",   icon_charge_battery),
    ("d_coolheaded",       icon_coolheaded),
    ("d_leap",             icon_leap),
    ("d_stack",            icon_stack),
    ("d_doom_and_gloom",   icon_doom_and_gloom),
    ("d_rip_and_tear",     icon_rip_and_tear),
    ("d_sunder",           icon_sunder),
    ("d_defragment",       icon_defragment),
    ("d_capacitor",        icon_capacitor),
    ("d_loop",             icon_loop),
    ("d_glacier",          icon_glacier),
    ("d_consume",          icon_consume),
    ("d_electrodynamics",  icon_electrodynamics),
    ("d_thunder_strike",   icon_thunder_strike),
]

# ============================================================
# GENERATE ALL CARDS
# ============================================================

print("Generating Ironclad card sprites (all red)...")
for name, pal_type, icon_fn in cards:
    make_card_sprite_pal(name, IRONCLAD_PAL, icon_fn)

print("\nGenerating Silent card sprites (all green)...")
for name, icon_fn in silent_cards:
    make_card_sprite_pal(name, SILENT_PAL, icon_fn)

print("\nGenerating Defect card sprites (all blue)...")
for name, icon_fn in defect_cards:
    make_card_sprite_pal(name, DEFECT_PAL, icon_fn)

total = len(cards) + len(silent_cards) + len(defect_cards)
print(f"\nDone! Generated {total} card sprites in {GRAPHICS_DIR}")
