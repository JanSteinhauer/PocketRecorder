"""Generate STLs for the pocket recorder case.

Mirrors pocket_recorder_case.scad (the SCAD stays the editable source of
truth; rerun this or use OpenSCAD after changing dimensions).

Usage: python generate_stl.py  ->  case_bottom.stl, case_lid.stl
"""

from pathlib import Path

import numpy as np
import trimesh
from trimesh.creation import box, cylinder

# ---------------- Parameters (keep in sync with the .scad) ----------------
INNER_L, INNER_W, INNER_H = 92.0, 52.0, 22.0
WALL, CORNER_R = 2.0, 4.0
LID_T, LIP_H = 2.0, 3.0
OUTER_L, OUTER_W = INNER_L + 2 * WALL, INNER_W + 2 * WALL

ESP_L, ESP_W, ESP_STANDOFF_H = 56.0, 28.5, 5.0
ESP_POS = (3.0, 2.0)
BAT_L, BAT_W, BAT_H = 52.0, 36.0, 8.0
BAT_POS = (3.0, INNER_W - BAT_W - 2.0)

OLED_WIN = (26.0, 15.0)
OLED_PITCH = 23.5
OLED_CENTER = (24.0, INNER_W / 2 + 10.0)
BTN_D, BTN_SPACING = 7.5, 16.0
BTN_CENTER = (24.0, INNER_W / 2 - 14.0)
MIC_CENTER = (70.0, INNER_W / 2 + 16.0)

USB_W, USB_H = 13.0, 8.0
USB_Z = ESP_STANDOFF_H + 1.0
USB_Y = ESP_POS[1] + ESP_W / 2

POST_D, SCREW_PILOT = 6.0, 1.8
SEG = 48


# ---------------- Helpers ----------------
def cyl(d: float, h: float, at=(0, 0, 0)) -> trimesh.Trimesh:
    c = cylinder(radius=d / 2, height=h, sections=SEG)
    c.apply_translation((at[0], at[1], at[2] + h / 2))  # base at z
    return c


def cube(size, at=(0, 0, 0)) -> trimesh.Trimesh:
    b = box(extents=size)
    b.apply_translation([at[i] + size[i] / 2 for i in range(3)])
    return b


def rbox(l, w, h, r) -> trimesh.Trimesh:
    corners = [cyl(2 * r, h, (x, y, 0)) for x in (r, l - r) for y in (r, w - r)]
    return trimesh.util.concatenate(corners).convex_hull


def union(parts):
    return trimesh.boolean.union(parts, engine="manifold")


def diff(base, cutters):
    return trimesh.boolean.difference([base] + cutters, engine="manifold")


def post_xy():
    return [(x, y)
            for x in (POST_D / 2, INNER_L - POST_D / 2)
            for y in (POST_D / 2, INNER_W - POST_D / 2)]


# ---------------- Bottom shell ----------------
def bottom_shell() -> trimesh.Trimesh:
    shell = diff(
        rbox(OUTER_L, OUTER_W, INNER_H + WALL, CORNER_R),
        [
            rbox(INNER_L, INNER_W, INNER_H + 1, CORNER_R - WALL / 2)
            .apply_translation((WALL, WALL, WALL)),
            cube((WALL + 0.2, USB_W, USB_H),
                 (-0.1, WALL + USB_Y - USB_W / 2, WALL + USB_Z)),
        ],
    )

    extras = []
    # corner screw posts with pilot holes
    for x, y in post_xy():
        post = diff(cyl(POST_D, INNER_H, (x, y, 0)),
                    [cyl(SCREW_PILOT, 8.1, (x, y, INNER_H - 8))])
        extras.append(post.apply_translation((WALL, WALL, WALL)))
    # ESP32 support rails
    for dy in (0.0, ESP_W - 2.0):
        extras.append(cube((ESP_L, 2.0, ESP_STANDOFF_H),
                           (WALL + ESP_POS[0], WALL + ESP_POS[1] + dy, WALL)))
    # battery pocket walls
    tray = diff(
        cube((BAT_L + 3, BAT_W + 3, BAT_H),
             (WALL + BAT_POS[0] - 1.5, WALL + BAT_POS[1] - 1.5, WALL)),
        [cube((BAT_L, BAT_W, BAT_H + 0.2),
              (WALL + BAT_POS[0], WALL + BAT_POS[1], WALL - 0.1))],
    )
    extras.append(tray)

    return union([shell] + extras)


# ---------------- Lid ----------------
def lid() -> trimesh.Trimesh:
    plate = rbox(OUTER_L, OUTER_W, LID_T, CORNER_R)
    lip = diff(
        rbox(INNER_L - 0.5, INNER_W - 0.5, LIP_H, CORNER_R - WALL / 2)
        .apply_translation((WALL + 0.25, WALL + 0.25, -LIP_H)),
        [rbox(INNER_L - 3.7, INNER_W - 3.7, LIP_H + 0.2, CORNER_R - WALL)
         .apply_translation((WALL + 1.85, WALL + 1.85, -LIP_H - 0.1))],
    )
    body = union([plate, lip])

    cutters = [
        cube((OLED_WIN[0], OLED_WIN[1], LID_T + LIP_H + 0.2),
             (WALL + OLED_CENTER[0] - OLED_WIN[0] / 2,
              WALL + OLED_CENTER[1] - OLED_WIN[1] / 2, -LIP_H - 0.1)),
    ]
    for i in (-1, 0, 1):  # button holes
        cutters.append(cyl(BTN_D, LID_T + 0.2,
                           (WALL + BTN_CENTER[0] + i * BTN_SPACING,
                            WALL + BTN_CENTER[1], -0.1)))
    for dx in (-3, 0, 3):  # mic grid
        for dy in (-3, 0, 3):
            cutters.append(cyl(1.2, LID_T + 0.2,
                               (WALL + MIC_CENTER[0] + dx,
                                WALL + MIC_CENTER[1] + dy, -0.1)))
    for x, y in post_xy():  # screw through-holes + countersink
        cutters.append(cyl(2.4, LID_T + 0.2, (WALL + x, WALL + y, -0.1)))
        cs = trimesh.creation.cone(radius=2.25, height=2.4, sections=SEG)
        cs.apply_transform(trimesh.transformations.rotation_matrix(np.pi, (1, 0, 0)))
        cs.apply_translation((WALL + x, WALL + y, LID_T + 1.3))
        cutters.append(cs)

    result = diff(body, cutters)

    posts = [cyl(4.0, LIP_H + 1,
                 (WALL + OLED_CENTER[0] + dx * OLED_PITCH / 2,
                  WALL + OLED_CENTER[1] + dy * OLED_PITCH / 2, -LIP_H - 1))
             for dx in (-1, 1) for dy in (-1, 1)]
    result = union([result] + posts)

    # flip for printing (top face down on the bed)
    result.apply_transform(trimesh.transformations.rotation_matrix(np.pi, (1, 0, 0)))
    result.apply_translation((0, OUTER_W, LID_T))
    return result


def main() -> None:
    out = Path(__file__).parent
    for name, mesh in (("case_bottom", bottom_shell()), ("case_lid", lid())):
        assert mesh.is_watertight, f"{name} is not watertight"
        mesh.export(out / f"{name}.stl")
        print(f"{name}.stl  ok  ({len(mesh.faces)} faces, "
              f"{mesh.bounding_box.extents.round(1)} mm)")


if __name__ == "__main__":
    main()
