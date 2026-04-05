#!/usr/bin/env python3
"""Generate per-card icon sprites with card name labels.
131 cards, each gets icon silhouette + palette + name label."""

import struct, os, math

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

TRANS = (255, 0, 255)

RED_PAL = [
    TRANS, (40,10,10), (180,30,30), (220,60,60), (255,100,80),
    (140,20,20), (255,200,150), (200,180,160), (255,255,200),
    (100,100,100), (60,60,60), (180,140,60), (120,80,40),
    (80,160,80), (60,120,200), (255,255,255),
]
GREEN_PAL = [
    TRANS, (10,30,15), (30,140,50), (50,180,70), (80,220,100),
    (20,100,35), (180,255,180), (200,180,160), (255,255,200),
    (100,100,100), (60,60,60), (180,140,60), (120,80,40),
    (180,30,180), (60,120,200), (255,255,255),
]
BLUE_PAL = [
    TRANS, (10,15,40), (30,60,180), (50,90,220), (80,140,255),
    (20,40,120), (180,200,255), (200,180,160), (255,255,200),
    (100,100,100), (60,60,60), (180,140,60), (120,80,40),
    (200,60,200), (60,200,200), (255,255,255),
]

def px_new():
    return [[0]*32 for _ in range(32)]

def rect(px, x1, y1, x2, y2, c):
    for y in range(y1, y2+1):
        for x in range(x1, x2+1):
            if 0<=y<32 and 0<=x<32: px[y][x] = c

def border(px, x1, y1, x2, y2, c):
    for x in range(x1, x2+1):
        if 0<=y1<32: px[y1][x] = c
        if 0<=y2<32: px[y2][x] = c
    for y in range(y1, y2+1):
        if 0<=x1<32: px[y][x1] = c
        if 0<=x2<32: px[y][x2] = c

def line(px, x1, y1, x2, y2, c):
    dx=abs(x2-x1); dy=abs(y2-y1)
    sx=1 if x1<x2 else -1; sy=1 if y1<y2 else -1
    err=dx-dy
    while True:
        if 0<=y1<32 and 0<=x1<32: px[y1][x1]=c
        if x1==x2 and y1==y2: break
        e2=2*err
        if e2>-dy: err-=dy; x1+=sx
        if e2<dx: err+=dx; y1+=sy

def dot(px, x, y, c):
    if 0<=y<32 and 0<=x<32: px[y][x]=c

def card_frame(px):
    rect(px, 1, 1, 30, 30, 1)
    border(px, 0, 0, 31, 31, 2)
    border(px, 1, 1, 30, 30, 2)
    rect(px, 3, 8, 28, 22, 10)
    rect(px, 3, 2, 10, 7, 5)
    border(px, 3, 2, 10, 7, 2)
    rect(px, 3, 23, 28, 29, 1)

# Tiny 3x5 font - fits 8 chars across 26px label area (3px char + 1px gap = 4px each, minus last gap)
# But for longer names we use 2 lines: line1 at y=23, line2 at y=27 (if needed)
FONT = {
    'A': [0b111,0b101,0b111,0b101,0b101],
    'B': [0b110,0b101,0b110,0b101,0b110],
    'C': [0b111,0b100,0b100,0b100,0b111],
    'D': [0b110,0b101,0b101,0b101,0b110],
    'E': [0b111,0b100,0b110,0b100,0b111],
    'F': [0b111,0b100,0b110,0b100,0b100],
    'G': [0b111,0b100,0b101,0b101,0b111],
    'H': [0b101,0b101,0b111,0b101,0b101],
    'I': [0b111,0b010,0b010,0b010,0b111],
    'J': [0b011,0b001,0b001,0b101,0b111],
    'K': [0b101,0b101,0b110,0b101,0b101],
    'L': [0b100,0b100,0b100,0b100,0b111],
    'M': [0b101,0b111,0b111,0b101,0b101],
    'N': [0b101,0b111,0b111,0b101,0b101],
    'O': [0b111,0b101,0b101,0b101,0b111],
    'P': [0b111,0b101,0b111,0b100,0b100],
    'Q': [0b111,0b101,0b101,0b111,0b001],
    'R': [0b110,0b101,0b110,0b101,0b101],
    'S': [0b111,0b100,0b111,0b001,0b111],
    'T': [0b111,0b010,0b010,0b010,0b010],
    'U': [0b101,0b101,0b101,0b101,0b111],
    'V': [0b101,0b101,0b101,0b101,0b010],
    'W': [0b101,0b101,0b111,0b111,0b101],
    'X': [0b101,0b101,0b010,0b101,0b101],
    'Y': [0b101,0b101,0b010,0b010,0b010],
    'Z': [0b111,0b001,0b010,0b100,0b111],
    ' ': [0b000,0b000,0b000,0b000,0b000],
}

def draw_text_at(px, text, sx, cy, color):
    """Draw text starting at sx, centered vertically at cy. Returns width used."""
    x = sx
    for ch in text.upper():
        if ch not in FONT:
            x += 2  # space for unknown
            continue
        rows = FONT[ch]
        for r in range(5):
            for c in range(3):
                if rows[r] & (1 << (2 - c)):
                    dot(px, x + c, cy + r, color)
        x += 4  # 3px char + 1px gap
    return x - sx

def text_width(text):
    """Calculate pixel width of text."""
    return len(text) * 4 - 1 if text else 0

def draw_label(px, name, color=15):
    """Draw card name in the label area (y=23 to y=29, x=4 to x=27).
    Uses 1 line if it fits (up to 6 chars), otherwise 2 lines."""
    name = name.upper()
    # Label area: 24px wide (x=4 to x=27), 7px tall (y=23 to y=29)
    max_chars_per_line = 6  # 6 chars * 4px = 24px (last char no gap = 23px)

    if len(name) <= max_chars_per_line:
        # Single line, vertically centered
        w = text_width(name)
        sx = 16 - w // 2
        draw_text_at(px, name, sx, 25, color)
    else:
        # Two lines - split at space or at max_chars_per_line
        split = -1
        for i in range(min(len(name), max_chars_per_line), 0, -1):
            if name[i-1] == ' ':
                split = i - 1
                break
        if split < 0:
            split = max_chars_per_line

        line1 = name[:split].strip()
        line2 = name[split:].strip()
        if len(line2) > max_chars_per_line:
            line2 = line2[:max_chars_per_line]

        w1 = text_width(line1)
        w2 = text_width(line2)
        draw_text_at(px, line1, 16 - w1 // 2, 23, color)
        draw_text_at(px, line2, 16 - w2 // 2, 29, color)


# ============================================================
# ICON SILHOUETTES
# ============================================================

def icon_atk(px):
    line(px, 10, 20, 22, 8, 7); line(px, 11, 20, 23, 8, 15)
    line(px, 9, 18, 13, 18, 9); dot(px, 10, 19, 11)

def icon_def(px):
    for y in range(10, 22):
        hw = 6 - max(0, (y - 16))
        if hw < 1: hw = 1
        rect(px, 16 - hw, y, 16 + hw, y, 3)
    border(px, 10, 10, 22, 16, 2)
    line(px, 10, 16, 16, 22, 2); line(px, 22, 16, 16, 22, 2)
    dot(px, 16, 13, 15)

def icon_dbf(px):
    rect(px, 13, 10, 19, 17, 15); rect(px, 12, 11, 20, 16, 15)
    rect(px, 14, 18, 18, 19, 15)
    rect(px, 13, 12, 14, 13, 1); rect(px, 18, 12, 19, 13, 1)
    dot(px, 16, 15, 1); dot(px, 15, 18, 1); dot(px, 17, 18, 1)

def icon_aoe(px):
    for a in range(0, 360, 3):
        r = 3 + a / 60; rad = math.radians(a)
        dot(px, int(16 + r * math.cos(rad)), int(15 + r * math.sin(rad)), 3)

def icon_cmb(px):
    for y in range(11, 19):
        hw = 3 - max(0, (y - 15))
        if hw < 1: hw = 1
        rect(px, 10 - hw, y, 10 + hw, y, 3)
    line(px, 17, 19, 24, 10, 7); line(px, 18, 19, 25, 10, 15)

def icon_x2(px):
    line(px, 11, 10, 19, 20, 7); line(px, 12, 10, 20, 20, 15)
    line(px, 15, 10, 23, 20, 7); line(px, 16, 10, 24, 20, 15)

def icon_drw(px):
    rect(px, 11, 10, 17, 20, 7); border(px, 11, 10, 17, 20, 9)
    rect(px, 15, 11, 21, 21, 7); border(px, 15, 11, 21, 21, 9)
    dot(px, 18, 14, 3)

def icon_buf(px):
    line(px, 16, 9, 11, 16, 4); line(px, 16, 9, 21, 16, 4)
    rect(px, 14, 16, 18, 21, 3); dot(px, 16, 9, 15)

def icon_psn(px):
    rect(px, 14, 14, 18, 20, 13); rect(px, 13, 15, 19, 19, 13)
    dot(px, 16, 12, 13); dot(px, 15, 13, 13); dot(px, 17, 13, 13)
    dot(px, 15, 15, 6)

def icon_zap(px):
    line(px, 17, 9, 13, 15, 8); line(px, 13, 15, 19, 15, 8)
    line(px, 19, 15, 14, 22, 8); line(px, 18, 9, 14, 15, 15)
    dot(px, 14, 22, 15)

def icon_ice(px):
    line(px, 16, 9, 16, 21, 14); line(px, 10, 15, 22, 15, 14)
    line(px, 12, 11, 20, 19, 6); line(px, 20, 11, 12, 19, 6)
    dot(px, 16, 15, 15)

def icon_orb(px):
    for a in range(360):
        rad = math.radians(a)
        dot(px, int(16 + 5 * math.cos(rad)), int(15 + 5 * math.sin(rad)), 5)
    rect(px, 14, 13, 18, 17, 10); dot(px, 16, 15, 13)

def icon_spl(px):
    dot(px, 16, 9, 8)
    for pts in [(16,9,14,13),(16,9,18,13),(10,15,14,13),(22,15,18,13),
                (10,15,14,17),(22,15,18,17),(16,21,14,17),(16,21,18,17)]:
        line(px, *pts, 11)
    dot(px, 16, 15, 15)

ICON_FNS = [icon_atk, icon_def, icon_dbf, icon_aoe, icon_cmb, icon_x2,
            icon_drw, icon_buf, icon_psn, icon_zap, icon_ice, icon_orb, icon_spl]

# ============================================================
# ALL 131 CARDS: (id, filename, icon_idx, palette, display_name)
# icon: 0=atk 1=def 2=dbf 3=aoe 4=cmb 5=x2 6=drw 7=buf 8=psn 9=zap 10=ice 11=orb 12=spl
# ============================================================

CARDS = [
    # IRONCLAD 0-44
    ( 0, "c000", 0, 'r', "STRIKE"),
    ( 1, "c001", 1, 'r', "DEFEND"),
    ( 2, "c002", 2, 'r', "BASH"),
    ( 3, "c003", 3, 'r', "CLEAVE"),
    ( 4, "c004", 4, 'r', "IRON WAVE"),
    ( 5, "c005", 6, 'r', "POMMEL"),
    ( 6, "c006", 5, 'r', "TWIN ST"),
    ( 7, "c007", 0, 'r', "ANGER"),
    ( 8, "c008",12, 'r', "BODY SL"),
    ( 9, "c009", 0, 'r', "CLASH"),
    (10, "c010", 5, 'r', "SWORD BM"),
    (11, "c011", 0, 'r', "HEADBT"),
    (12, "c012", 0, 'r', "WILD ST"),
    (13, "c013", 3, 'r', "THNCLP"),
    (14, "c014", 1, 'r', "ARMAMT"),
    (15, "c015", 6, 'r', "SHRUG"),
    (16, "c016", 1, 'r', "TRUE GR"),
    (17, "c017", 7, 'r', "FLEX"),
    (18, "c018", 6, 'r', "WARCRY"),
    (19, "c019",12, 'r', "HAVOC"),
    (20, "c020", 0, 'r', "CARNAGE"),
    (21, "c021", 2, 'r', "UPPERCT"),
    (22, "c022", 0, 'r', "HEMO ST"),
    (23, "c023", 3, 'r', "WHIRL"),
    (24, "c024", 0, 'r', "RAMPGE"),
    (25, "c025", 2, 'r', "CLOTHSL"),
    (26, "c026", 6, 'r', "BTL TR"),
    (27, "c027", 4, 'r', "FLAME B"),
    (28, "c028", 1, 'r', "GHOST A"),
    (29, "c029",12, 'r', "BLOOD"),
    (30, "c030",12, 'r', "ENTRNC"),
    (31, "c031", 2, 'r', "DISARM"),
    (32, "c032", 1, 'r', "PWR THR"),
    (33, "c033",12, 'r', "SECND W"),
    (34, "c034", 7, 'r', "SPOT WK"),
    (35, "c035", 7, 'r', "INFLAM"),
    (36, "c036", 7, 'r', "METAL"),
    (37, "c037", 7, 'r', "COMBST"),
    (38, "c038", 7, 'r', "RUPTRE"),
    (39, "c039", 0, 'r', "BLUDGN"),
    (40, "c040",12, 'r', "FEED"),
    (41, "c041", 3, 'r', "REAPER"),
    (42, "c042",12, 'r', "OFFER"),
    (43, "c043", 1, 'r', "IMPERV"),
    (44, "c044", 7, 'r', "DEMON F"),

    # SILENT 45-87
    (45, "c045", 2, 'g', "NEUTRL"),
    (46, "c046", 1, 'g', "SURVVR"),
    (47, "c047", 0, 'g', "SHIV"),
    (48, "c048", 5, 'g', "DAG SP"),
    (49, "c049", 8, 'g', "PSN ST"),
    (50, "c050", 6, 'g', "QCK SL"),
    (51, "c051", 0, 'g', "FLY KN"),
    (52, "c052", 2, 'g', "SUCKR P"),
    (53, "c053", 0, 'g', "SLICE"),
    (54, "c054", 6, 'g', "DAG TH"),
    (55, "c055", 0, 'g', "PREDTR"),
    (56, "c056",12, 'g', "BLADE D"),
    (57, "c057", 1, 'g', "DEFLCT"),
    (58, "c058", 1, 'g', "DODGE"),
    (59, "c059", 6, 'g', "BKFLIP"),
    (60, "c060", 6, 'g', "PREPRD"),
    (61, "c061",12, 'g', "OUTMAN"),
    (62, "c062", 4, 'g', "CLK DG"),
    (63, "c063", 8, 'g', "DEADLY"),
    (64, "c064", 4, 'g', "LEG SW"),
    (65, "c065", 4, 'g', "DASH"),
    (66, "c066", 5, 'g', "SKEWER"),
    (67, "c067", 5, 'g', "RIDDLE"),
    (68, "c068", 5, 'g', "EVISCR"),
    (69, "c069", 8, 'g', "CATLST"),
    (70, "c070", 1, 'g', "BLUR"),
    (71, "c071", 6, 'g', "ESCAPE"),
    (72, "c072", 8, 'g', "NOX FM"),
    (73, "c073", 7, 'g', "ACCRCY"),
    (74, "c074", 7, 'g', "FOOTWK"),
    (75, "c075", 7, 'g', "CALTRP"),
    (76, "c076", 8, 'g', "ENVNOM"),
    (77, "c077", 7, 'g', "1000 CT"),
    (78, "c078", 7, 'g', "AFT IM"),
    (79, "c079",12, 'g', "ADRNAL"),
    (80, "c080", 3, 'g', "DDD"),
    (81, "c081", 5, 'g', "GLASS K"),
    (82, "c082",12, 'g', "BULLET"),
    (83, "c083",12, 'g', "PHNTSL"),
    (84, "c084", 0, 'g', "GRAND F"),
    (85, "c085", 7, 'g', "WRAITH"),
    (86, "c086", 8, 'g', "CORPSE"),
    (87, "c087", 7, 'g', "TOOLS"),

    # DEFECT 88-130
    (88, "c088", 9, 'b', "ZAP"),
    (89, "c089",11, 'b', "DUALCST"),
    (90, "c090", 9, 'b', "BALL LT"),
    (91, "c091",10, 'b', "COLD SN"),
    (92, "c092", 2, 'b', "BEAM C"),
    (93, "c093", 6, 'b', "COMPIL"),
    (94, "c094", 2, 'b', "GO4EYE"),
    (95, "c095", 0, 'b', "STREAM"),
    (96, "c096", 3, 'b', "SWP BM"),
    (97, "c097", 0, 'b', "CLAW"),
    (98, "c098", 5, 'b', "BARRGE"),
    (99, "c099", 4, 'b', "CHRG B"),
    (100,"c100",10, 'b', "COOLHD"),
    (101,"c101", 1, 'b', "LEAP"),
    (102,"c102", 1, 'b', "STACK"),
    (103,"c103", 1, 'b', "HOLOGM"),
    (104,"c104", 6, 'b', "REBOOT"),
    (105,"c105",12, 'b', "TURBO"),
    (106,"c106",11, 'b', "DOOM G"),
    (107,"c107", 5, 'b', "RIP TR"),
    (108,"c108", 0, 'b', "SUNDR"),
    (109,"c109",10, 'b', "BLZZRD"),
    (110,"c110", 0, 'b', "MELTER"),
    (111,"c111",10, 'b', "GLACIR"),
    (112,"c112",12, 'b', "CONSUM"),
    (113,"c113",11, 'b', "CHAOS"),
    (114,"c114", 6, 'b', "SEEK"),
    (115,"c115",12, 'b', "WHT NS"),
    (116,"c116", 6, 'b', "SKIM"),
    (117,"c117", 7, 'b', "DEFRAG"),
    (118,"c118", 7, 'b', "CAPACR"),
    (119,"c119", 7, 'b', "LOOP"),
    (120,"c120", 7, 'b', "HEATSK"),
    (121,"c121", 9, 'b', "STORM"),
    (122,"c122", 9, 'b', "STATIC"),
    (123,"c123", 9, 'b', "ELCTRO"),
    (124,"c124", 9, 'b', "THNDR"),
    (125,"c125", 0, 'b', "HYPER"),
    (126,"c126",11, 'b', "METEOR"),
    (127,"c127", 7, 'b', "CREATV"),
    (128,"c128", 7, 'b', "ECHO F"),
    (129,"c129", 7, 'b', "BUFFER"),
    (130,"c130", 7, 'b', "MCH LN"),
]

PAL_MAP = {'r': RED_PAL, 'g': GREEN_PAL, 'b': BLUE_PAL}

# ============================================================
# GENERATE
# ============================================================
os.makedirs(GRAPHICS_DIR, exist_ok=True)

print(f"Generating {len(CARDS)} per-card icon sprites...")
for card_id, fname, icon_idx, pal_key, display_name in CARDS:
    px = px_new()
    card_frame(px)
    ICON_FNS[icon_idx](px)
    draw_label(px, display_name)
    pal = PAL_MAP[pal_key]
    filepath = os.path.join(GRAPHICS_DIR, f"{fname}.bmp")
    write_bmp_4bit(filepath, 32, 32, pal, px)
    jsonpath = os.path.join(GRAPHICS_DIR, f"{fname}.json")
    with open(jsonpath, 'w') as f:
        f.write('{"type": "sprite", "height": 32}\n')

print(f"Done! Generated {len(CARDS)} card sprites in {GRAPHICS_DIR}")
