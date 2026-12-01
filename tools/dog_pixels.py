"""dog_pixels.py – der Pfotchi-Hund als Pixel-Raster (24x24), Vorlage: Stil-Richtlinie docs/STIL.md.
Jedes Raster-Pixel wird im Sprite 2x2 groß (48x48), im Spiel nochmal 2-fach -> grobe LCD-Pixel.
Wird von make_placeholders.py benutzt."""
W = 24

HEAD = """
....####.......####.....
...#=ooo#.....#ooo=#....
...#==oo##.#.##oo==#....
....#==oo#o#o#oo==#.....
....#=ooooooooooo=#.....
...#ooooooooooooooo#....
...#oooooooooooooooo#...
..#oooooooooooooooooo#..
..#oooooooooooooooooo#..
..#oooooooooooooooooo#..
..#oooooooooooooooooo#..
..#oooooooooooooooooo#..
...#oooooooooooooooo#...
....##oooooooooooo##....
"""
# Kopf mit hängenden Ohren (traurig, krank, schläft)
HEAD_DOWN = """
........................
........................
.......#########........
.....##ooooooooo##......
..##ooooooooooooooo##...
.#==#oooooooooooooo#==#.
.#==#oooooooooooooo#==#.
.#==#oooooooooooooo#==#.
.#=#oooooooooooooooo#=#.
..##oooooooooooooooo##..
..#oooooooooooooooooo#..
..#oooooooooooooooooo#..
...#oooooooooooooooo#...
....##oooooooooooo##....
"""
# Gesichter: 7 Zeilen x 16 Spalten, Platz im Kopf ab Zeile 6, Spalte 4
FACES = {
"idle": """
oooo##ooooo##ooo
ooo#o##ooo#o##oo
ooo####ooo####oo
oooo##ooooo##ooo
--ooooo###ooo--o
oooooooo#ooooooo
oooooo##o##ooooo
""",
"half": """
oooooooooooooooo
oooooooooooooooo
ooo####ooo####oo
oooo##ooooo##ooo
--ooooo###ooo--o
oooooooo#ooooooo
oooooo##o##ooooo
""",
"happy": """
oooooooooooooooo
oooo##ooooo##ooo
ooo#oo#ooo#oo#oo
oooooooooooooooo
--ooooo###ooo--o
oooooo#####ooooo
ooooooo#-#oooooo
""",
"sad": """
ooo#ooooooooo#oo
oooo##ooooo##ooo
ooo#o##ooo#o##oo
ooo####ooo####oo
--o-#oo###ooo--o
ooo-oooooooooooo
ooooooo###oooooo
""",
"eat": """
oooooooooooooooo
oooo##ooooo##ooo
ooo#oo#ooo#oo#oo
oooooooooooooooo
--ooooo###ooo--o
ooooooo###oooooo
ooooooo#-#oooooo
""",
"sleep": """
oooooooooooooooo
oooooooooooooooo
ooo####ooo####oo
oooooooooooooooo
--ooooo###ooo--o
oooooooo#ooooooo
ooooooo###oooooo
""",
"sick": """
oooooooooooooooo
ooo#oo#ooo#oo#oo
oooo##ooooo##ooo
ooo#oo#ooo#oo#oo
ooooooo###oooooo
oooooooooooooooo
oooooo#o#o#ooooo
""",
}

BODY_A = """
..##.###oooooooooo##....
.#oo#..#oooooooooo#.....
#o#oo#.#ooooooooooo#....
#ooo#o#oooooooooooo#....
#o#oo#ooooooooooooo#....
.#ooo#oooooooooooooo#...
..#oo#oooooooooooooo#...
...##o#ooo#oooo#ooo#....
.....#oooo#oooo#ooo#....
.....######....#####....
"""
BODY_B = """
.##.#..#oooooooooo##....
#oo#o#.#oooooooooo#.....
#o#oo#.#ooooooooooo#....
#oooo#.#ooooooooooo#....
.#oo#o#oooooooooooo#....
..##oo#ooooooooooooo#...
....#o#ooooooooooooo#...
.....#o#ooo#oooo#ooo#...
.....#oooo#oooo#ooo#....
.....######....#####....
"""
# Junghund: kurzer Körper, kleiner Schwanz
BODY_CHILD = """
...##.##oooooooooo##....
..#oo##ooooooooooooo#...
..#o#oooooooooooooooo#..
...##o#ooo#oooo#ooo#....
.....#oooo#oooo#ooo#....
.....######....#####....
"""
BODY_CHILD_B = """
..#o#.##oooooooooo##....
..#oo##ooooooooooooo#...
...##ooooooooooooooo#...
.....#o#ooo#oooo#ooo#...
.....#oooo#oooo#ooo#....
.....######....#####....
"""
FEET_BABY = """
.....#oo#......#oo#.....
.....####......####.....
"""
# liegend (schläft): Körper als Laib, Schwanz um den Körper gelegt
BODY_LIE = """
..##....................
.#oo#..##############...
#o#oo##oooooooooooooo#..
#ooo#ooooooooooooooooo#.
.#oo#ooooooooooooooooo#.
..##################....
"""


def grid(s):
    rows = [r for r in s.strip("\n").split("\n")]
    for r in rows:
        assert len(r) == len(rows[0]), (len(r), r)
    return rows


class Canvas:
    def __init__(self):
        self.c = [["."] * W for _ in range(W)]

    def put(self, part, x=0, y=0, keep="."):
        for j, row in enumerate(grid(part) if isinstance(part, str) else part):
            for i, ch in enumerate(row):
                if ch != keep and 0 <= y + j < W and 0 <= x + i < W:
                    self.c[y + j][x + i] = ch

    def set(self, pts, ch):
        for x, y in pts:
            if 0 <= y < W and 0 <= x < W:
                self.c[y][x] = ch

    def dither(self, x0, y0, x1, y1, src="o", dst="-"):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if (x + y) % 2 == 0 and self.c[y][x] == src:
                    self.c[y][x] = dst

    def recolor(self, x0, y0, x1, y1, src, dst):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                if self.c[y][x] == src:
                    self.c[y][x] = dst

    def rows(self):
        return ["".join(r) for r in self.c]


POSES = ["idle1", "idle2", "happy", "sad", "eat", "sleep", "sick"]


def head(cv, form, pose, hy):
    down = pose in ("sad", "sick", "sleep")
    cv.put(HEAD_DOWN if down else HEAD, 0, hy)
    if form == "teen" and not down:  # ein Ohr hängt frech herunter
        cv.put(["....####", "...#oooo", "...#oooo", "....#ooo"], 0, hy)
        cv.put(["..##.", ".#==#", ".#==#", ".#=#."], 0, hy + 3)
    if form == "rascal":  # zerzaustes Büschel, angeknabbertes Ohr
        cv.put([".#.#.#.", "#o#o#o#"], 8, hy + 1 if not down else hy + 1)
        if not down:
            cv.set([(16, hy), (17, hy)], ".")
            cv.set([(15, hy + 1), (16, hy + 1)], "#")
    fname = {"idle1": "idle", "idle2": "idle"}.get(pose, pose)
    if form == "cozy" and pose in ("idle1", "idle2"):
        fname = "half"
    cv.put(FACES[fname], 4, hy + 6)
    if form == "rascal":  # dunkler Fleck ums rechte Auge
        for (x, y) in ((13, 6), (14, 6), (17, 6), (18, 6), (13, 7), (18, 7), (19, 7), (13, 8), (18, 8), (19, 8),
                       (13, 9), (14, 9), (17, 9), (18, 9), (19, 9), (15, 10), (16, 10)):
            if cv.c[hy + y][x] in "o-":
                cv.c[hy + y][x] = "="
    if pose == "sick":
        cv.dither(3, hy + 4, 20, hy + 12)
        cv.put(["..#..", ".#o#.", "#ooo#", ".###."], 19, hy + 1 if form != "baby" else hy + 2)


def dog(form, pose):
    cv = Canvas()
    if pose == "sleep":
        if form == "baby":
            cv.put(FEET_BABY, 0, 22)
            head(cv, form, pose, 10)
        else:
            cv.put(BODY_LIE, 0, 18)
            head(cv, form, pose, 9)
            cv.put(["#oo##oo#", "########"], 8, 22)  # Pfoten vorne
        return cv.rows()
    bob = 1 if pose == "idle2" else 0
    dip = {"eat": 2, "sad": 1, "sick": 1}.get(pose, 0)
    wag = pose in ("idle2", "happy", "eat")
    if form == "baby":
        cv.put(FEET_BABY, 0, 22)
        head(cv, form, pose, 8 + bob + dip)
    elif form == "child":
        cv.put(BODY_CHILD_B if wag else BODY_CHILD, 0, 18)
        head(cv, form, pose, 5 + bob + dip)
    else:
        cv.put(BODY_B if wag else BODY_A, 0, 14)
        if form == "cozy":  # Strickpulli
            cv.recolor(6, 15, 20, 19, "o", "-")
            for y in (16, 18):
                cv.dither(6, y, 20, y, "-", "o")
        if form == "rascal":
            cv.recolor(0, 14, 23, 23, "o", "-")
            cv.recolor(9, 16, 16, 19, "-", "o")  # heller Bauch
        head(cv, form, pose, 0 + bob + dip)
        if form == "sunny":  # Halstuch
            y = 13 + bob + dip
            cv.put(["#############", ".#=========#.", "..#=======#..", "...#==o==#...", "....#===#....", ".....#=#.....",
                    "......#......"], 6, y)
            if pose in ("idle1", "happy"):
                cv.set([(1, 2), (0, 3), (1, 3), (2, 3), (1, 4)], "#")
    return cv.rows()


def egg(t):
    cv = Canvas()
    e = """
........#######.........
......##ooooooo##.......
.....#oo--ooooooo#......
....#oo----oooooo-#.....
....#ooo--oooooo---#....
...#oooooooooooo---#....
...#ooooooooooooo-oo#...
..#ooo--ooooooooooooo#..
..#oo----oooo#o#ooooo#..
..#ooo--ooooo###ooooo#..
..#ooooooooooo#oooooo#..
..#ooooooooooooooo--o#..
..#oooooooooooooo----#..
...#ooo--ooooooooo--#...
...#oo----oooooooooo#...
....#oo--ooooooooo#.....
.....##ooooooooo##......
.......#########........
"""
    cv.put(e, 1 if t else 0, 6)
    return cv.rows()


def ghost(up):
    cv = Canvas()
    g = """
.......#########........
......#---------#.......
.......#########........
........................
...##...########...##...
..#--#.#oooooooo#.#--#..
..#---#oooooooooo#---#..
..#--#oooooooooooo#--#..
...##oooooooooooooo##...
....#oooooooooooooo#....
....#oooooooooooooo#....
....#ooo##ooooo##oo#....
....#oo-ooooooooo-o#....
....#ooooooo##ooooo#....
....#oooooooooooooo#....
....#oooooooooooooo#....
....#oo#ooo#ooo#oo#.....
.....##.###.###.##......
"""
    cv.put(g, 0, 4 - 2 * up)
    return cv.rows()
