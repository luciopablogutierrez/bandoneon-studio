"""Button positions for the bandoneon charts, computed from note grids.

Reads the instrument grids of nicokaiser/bandoneon (MIT License,
Copyright (c) 2012-present Nico Kaiser, https://github.com/nicokaiser/bandoneon),
found in its src/data/instruments/*.ts, and prints one JSON document per
instrument with every button's row, column, chart position and open/close
MIDI notes.

The .ts files are parsed as data (string literals only); nothing from them is
imported or executed.

Geometry. The grid gives, per hand, rows from top to bottom and, in each row,
columns from left to right as seen on the usual charts. A leading '' is an
empty slot (it only shifts the row), and an empty row is a placeholder. The
placement follows the convention nicokaiser's renderer uses, restated here:

  * columns sit COL_PITCH apart; every odd row is shifted half a column left,
    which produces the honeycomb stagger;
  * rows sit ROW_PITCH apart;
  * each row bends into an arch: a button is lowered by
        (1 + row / 2) * ARCH_DEPTH * (1 - cos(pi * d / ARCH_SPAN))
    where d is its horizontal distance from the arch apex, so the outer
    buttons droop and lower rows droop more;
  * grids narrower than 9 columns are moved right by half a column per missing
    column, so every keyboard is centred under the same apex.

The raw positions are then scaled uniformly (aspect ratio kept) and centred
into the chart box the app uses (layout_data.blood: RIGHT_W x RIGHT_H,
LEFT_W x LEFT_H, with a MARGIN for the button radius), so the output is a
drop-in replacement for the x/y values there.

Usage:
  python -I tools/layout_from_grid.py <dir with .ts files> [instrument ...] [--out DIR]
Without --out it prints all documents to stdout as one JSON object.
"""

import json
import math
import os
import re
import sys

# Grid geometry in nicokaiser's units (button diameter 56).
COL_PITCH = 79.0
COL_PITCH_WIDE = 65.0  # used for grids of 10 or more columns
ROW_PITCH = 60.0
STAGGER = 40.0  # odd rows move this far left
ARCH_APEX = 320.0  # x of the highest point of the arch
ARCH_SPAN = 640.0  # 1 - cos(...) reaches its maximum this far from the apex
ARCH_DEPTH = 15.0
FULL_COLS = 9
CENTRE_SHIFT = 39.0  # per column missing from FULL_COLS
FIRST_X = 40.0  # x of column 0 in an even row
RADIUS = 28.0  # nicokaiser draws r=28 circles at (x+29, y+29)
CENTRE_OFFSET = 29.0

# The app's chart boxes (layout_data.blood) and the margin its data keeps.
BOXES = {"right": (546.0, 312.0), "left": (540.0, 292.0)}
MARGIN = 26.0

NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
FLATS = {"Db": "C#", "Eb": "D#", "Gb": "F#", "Ab": "G#", "Bb": "A#"}


def midi(note):
    m = re.fullmatch(r"([A-G][#b]?)(-?\d)", note)
    if not m:
        raise ValueError("not a note: %r" % note)
    pc = FLATS.get(m.group(1), m.group(1))
    return NAMES.index(pc) + 12 * (int(m.group(2)) + 1)


def name(m):
    return NAMES[m % 12] + str(m // 12 - 1)


def parse_ts(path):
    """The object literal after `export default`, read as JSON."""
    src = open(path, encoding="utf-8").read()
    src = re.sub(r"//[^\n]*", "", src)
    body = src[src.index("export default") + len("export default"):]
    body = body.strip().rstrip(";").strip()
    if re.search(r"[^\s\[\]{}:,'A-Za-z0-9#]", body):
        raise ValueError("%s: unexpected characters, refusing to parse" % path)
    body = re.sub(r"([A-Za-z_]\w*)\s*:", r'"\1":', body)
    body = body.replace("'", '"')
    body = re.sub(r",\s*([\]}])", r"\1", body)
    return json.loads(body)


def raw_positions(rows):
    """{(row, col): (x, y)} button centres in grid units for one note grid."""
    cols = max(len(r) for r in rows)
    used_rows = sum(1 for r in rows if r)
    shift_x = CENTRE_SHIFT * (FULL_COLS - cols) if cols < FULL_COLS else 0.0
    shift_y = -32.0 * (6 - used_rows) if used_rows < 6 else 0.0
    pitch = COL_PITCH_WIDE if cols >= 10 else COL_PITCH
    out = {}
    for r, row in enumerate(rows):
        for c, note in enumerate(row):
            if not note:
                continue
            left = shift_x + FIRST_X + c * pitch - (STAGGER if r % 2 else 0.0)
            d = left - ARCH_APEX
            droop = (1 + r / 2) * ARCH_DEPTH * (1 - math.cos(math.pi * d / ARCH_SPAN))
            top = shift_y + r * ROW_PITCH + droop
            out[(r, c)] = (left + CENTRE_OFFSET, top + CENTRE_OFFSET)
    return out


def hand_buttons(side):
    """Buttons of one hand: list of dicts with row, col, open, close, raw x/y."""
    if isinstance(side, dict):
        opening, closing = side["open"], side["close"]
    else:
        opening = closing = side
    pos = raw_positions(opening)
    if raw_positions(closing).keys() != pos.keys():
        raise ValueError("open and close grids have different shapes")
    keys = []
    for (r, c), (x, y) in sorted(pos.items()):
        o, k = midi(opening[r][c]), midi(closing[r][c])
        keys.append({"row": r, "col": c, "rx": x, "ry": y,
                     "open": o, "close": k, "open_name": name(o), "close_name": name(k)})
    return keys


def fit(keys, box):
    w, h = box
    xs = [k["rx"] for k in keys]
    ys = [k["ry"] for k in keys]
    gw, gh = max(xs) - min(xs), max(ys) - min(ys)
    s = min((w - 2 * MARGIN) / gw, (h - 2 * MARGIN) / gh)
    ox = (w - gw * s) / 2 - min(xs) * s
    oy = (h - gh * s) / 2 - min(ys) * s
    for k in keys:
        k["x"] = round(k["rx"] * s + ox, 1)
        k["y"] = round(k["ry"] * s + oy, 1)
        del k["rx"], k["ry"]
    gap = min(math.dist((a["x"], a["y"]), (b["x"], b["y"]))
              for i, a in enumerate(keys) for b in keys[i + 1:])
    return {"scale": round(s, 4), "min_centre_distance": round(gap, 1),
            "button_diameter": round(2 * RADIUS * s, 1)}


def instrument(path):
    data = parse_ts(path)
    doc = {"instrument": os.path.splitext(os.path.basename(path))[0],
           "source": "https://github.com/nicokaiser/bandoneon/blob/main/src/data/instruments/"
                     + os.path.basename(path),
           "source_license": "MIT, Copyright (c) 2012-present Nico Kaiser",
           "units": "points in the app's chart box, y down, fingers-up view as in the source charts",
           "hands": {}}
    for hand in ("right", "left"):
        keys = hand_buttons(data[hand])
        info = fit(keys, BOXES[hand])
        doc["hands"][hand] = dict(box={"w": BOXES[hand][0], "h": BOXES[hand][1]},
                                  count=len(keys), **info, buttons=keys)
    return doc


def main(argv):
    out_dir = None
    if "--out" in argv:
        i = argv.index("--out")
        out_dir = argv[i + 1]
        argv = argv[:i] + argv[i + 2:]
    if not argv:
        sys.exit(__doc__)
    src, names = argv[0], argv[1:]
    if not names:
        names = sorted(f[:-3] for f in os.listdir(src) if f.endswith(".ts"))
    docs = {n: instrument(os.path.join(src, n + ".ts")) for n in names}
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
        for n, d in docs.items():
            with open(os.path.join(out_dir, n + ".json"), "w", encoding="utf-8") as f:
                json.dump(d, f, indent=1, ensure_ascii=False)
            print(n, {h: v["count"] for h, v in d["hands"].items()})
    else:
        json.dump(docs, sys.stdout, indent=1, ensure_ascii=False)


if __name__ == "__main__":
    main(sys.argv[1:])
