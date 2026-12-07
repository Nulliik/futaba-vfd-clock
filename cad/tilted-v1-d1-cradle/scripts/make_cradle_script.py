"""Generates cradle_script.json: replaces the D1 mini snap posts of V1_60mm with a rigid cradle,
two rigid USB-end hooks and a removable front keeper on one M2 screw.
Run:  solidcraft-cli run cradle_script.json --in Start_from_V1_60mm.sc --save VFD_Clock_V1_60mm_D1_cradle.sc
"""
import json, os

OLD_HOLDER = [
    # supports, guides, snap arms, front stops, captures, USB arms/captures, root fillets
    42, 44, 45, 46, 49, 52, 54, 55, 56, 59,
    336, 337, 338, 339, 340, 341, 342, 343, 344,
    345, 346, 347, 348, 349, 350, 351, 352, 353, 354, 355,
    362, 363, 364, 365, 366, 367, 368, 369, 370, 371, 372, 373,
]

P = [  # name, expression, comment
    ("cr_side_gap", "0.15 mm", "Board long edge to cradle side wall."),
    ("cr_wall", "2 mm", "Cradle side wall thickness."),
    ("cr_wall_top", "board_z+controller_pcb_t+.8 mm", "Side/front walls end 0.8 mm above PCB top, below VFD back components."),
    ("cr_in", "controller_w/2+cr_side_gap", "Inner face of side walls."),
    ("cr_out", "cr_in+cr_wall", "Outer face of side walls."),
    ("cr_front_ped_x", "8.6 mm", "Front corner supports start here: clear of ESP-12 antenna under the board."),
    ("cr_front_ped_end", "controller_front+6 mm", "Front supports end before header pads (Y31)."),
    ("cr_rear_ped_start", "controller_back-6 mm", "Rear supports start after headers/shield."),
    ("cr_hook_x0", "6.6 mm", "Rigid USB-end hooks sit inside the existing Hood rear pockets (X 6.1..8.9)."),
    ("cr_hook_x1", "8.7 mm", "Outer X of rigid hooks."),
    ("cr_hook_overlap", ".8 mm", "Hook overlap over PCB top at USB end."),
    ("cr_hook_gap", ".05 mm", "Hook underside above PCB top."),
    ("cr_hook_top", "board_z+controller_pcb_t+cr_hook_gap+1.9 mm", "Hook top, below Hood pocket top Z17.9."),
    ("cr_post_back", "59.08 mm", "Back of hook posts; Hood pocket ends at Y59.3."),
    ("kp_gap", ".1 mm", "Keeper sliding clearance in its pocket."),
    ("kp_back", "controller_front-controller_rear_gap", "Keeper face that stops the PCB (USB insertion load)."),
    ("kp_t", "5.6 mm", "Keeper thickness along Y; 0.7 mm walls around M2 head recess."),
    ("kp_front", "kp_back-kp_t", "Front face of keeper."),
    ("kp_seat_z", "11 mm", "Floor of keeper pocket."),
    ("kp_top", "board_z+controller_pcb_t+1.2 mm", "Keeper top; stays under VFD back components."),
    ("kp_lip", "1.2 mm", "Keeper lip over PCB front edge."),
    ("kp_half", "cr_in-.15 mm", "Keeper half width."),
    ("abut_t", "2 mm", "Fixed abutment wall in front of keeper."),
    ("kp_screw_y", "kp_back-kp_t/2", "M2 keeper screw axis."),
]

cmds = [{"command": "timeline.suppress", "params": {"features": OLD_HOLDER, "suppressed": True}}]
for n, e, c in P:
    cmds.append({"command": "parameters.add", "params": {"name": n, "expression": e, "unit": "mm", "comment": c}})


def box(name, x0, y0, z0, lx, ly, lz, op="join", targets=("Base",), body_name=None):
    p = {"corner": [x0, y0, z0], "length": lx, "width": ly, "height": lz, "operation": op, "name": name}
    if op in ("join", "cut"):
        p["targets"] = list(targets)
        p["touching"] = "one_body"
    if body_name:
        p["body_name"] = body_name
    cmds.append({"command": "solid.box", "params": p})


for s, side in ((-1, "L"), (1, "R")):
    def X(a, b):  # returns (corner_x, length) for |x| in [a,b] on this side
        return (f"{s}*({b})" if s < 0 else f"{a}", f"({b})-({a})")
    # side wall, from abutment front to PCB USB end
    x0, lx = X("cr_in", "cr_out")
    box(f"Cradle_side_wall_{side}", x0, "kp_front-kp_gap-abut_t", "base_t-.5 mm", lx,
        "controller_back-(kp_front-kp_gap-abut_t)", "cr_wall_top-base_t+.5 mm")
    # front corner support
    x0, lx = X("cr_front_ped_x", "cr_in+.2 mm")
    box(f"Cradle_front_support_{side}", x0, "kp_back+.05 mm", "base_t-.5 mm", lx,
        "cr_front_ped_end-kp_back-.05 mm", "board_z-base_t+.5 mm")
    # rear support
    x0, lx = X("cr_hook_x0", "cr_in+.2 mm")
    box(f"Cradle_rear_support_{side}", x0, "cr_rear_ped_start", "base_t-.5 mm", lx,
        "controller_back+.02 mm-cr_rear_ped_start", "board_z-base_t+.5 mm")
    # hook post (low part ties into rear support, upper part behind PCB end)
    x0, lx = X("cr_hook_x0", "cr_hook_x1")
    box(f"Cradle_hook_post_low_{side}", x0, "controller_back-.01 mm", "base_t-.5 mm", lx,
        "cr_post_back-controller_back+.01 mm", "board_z-base_t+.5 mm")
    box(f"Cradle_hook_post_{side}", x0, "controller_back+controller_rear_gap", "board_z-.1 mm", lx,
        "cr_post_back-controller_back-controller_rear_gap", "cr_hook_top-board_z+.1 mm")
    box(f"Cradle_hook_{side}", x0, "controller_back+controller_rear_gap-cr_hook_overlap",
        "board_z+controller_pcb_t+cr_hook_gap", lx, "cr_hook_overlap+.01 mm",
        "cr_hook_top-board_z-controller_pcb_t-cr_hook_gap")

# keeper pocket floor block and abutment wall
box("Keeper_seat", "-cr_out", "kp_front-kp_gap-abut_t", "base_t-.5 mm", "2*cr_out",
    "kp_back+.1 mm-(kp_front-kp_gap-abut_t)", "kp_seat_z-base_t+.5 mm")
box("Keeper_abutment", "-cr_out", "kp_front-kp_gap-abut_t", "kp_seat_z-.1 mm", "2*cr_out",
    "abut_t", "cr_wall_top-kp_seat_z+.1 mm")
# M2 pilot into seat
cmds.append({"command": "solid.cylinder", "params": {"diameter": "vfd_m2_pilot_d", "height": "5.6 mm",
             "base": [0, "kp_screw_y", "kp_seat_z-5.5 mm"], "operation": "cut", "targets": ["Base"],
             "name": "Keeper_M2_pilot"}})

# removable keeper (separate printed part)
box("D1_keeper", "-kp_half", "kp_front", "kp_seat_z+kp_gap", "2*kp_half", "kp_t",
    "kp_top-kp_seat_z-kp_gap", op="new_body", body_name="D1_keeper")
box("D1_keeper_lip", "-kp_half", "kp_back-.01 mm", "board_z+controller_pcb_t+cr_hook_gap", "2*kp_half",
    "kp_lip+controller_rear_gap+.01 mm", "kp_top-board_z-controller_pcb_t-cr_hook_gap", op="join",
    targets=("D1_keeper",))
cmds.append({"command": "solid.cylinder", "params": {"diameter": "2.3 mm", "height": "20 mm",
             "base": [0, "kp_screw_y", "kp_seat_z-1 mm"], "operation": "cut", "targets": ["D1_keeper"],
             "name": "Keeper_M2_clearance"}})
cmds.append({"command": "solid.cylinder", "params": {"diameter": "4.2 mm", "height": "5 mm",
             "base": [0, "kp_screw_y", "kp_top-1.8 mm"], "operation": "cut", "targets": ["D1_keeper"],
             "name": "Keeper_M2_head_recess"}})
cmds.append({"command": "solid.chamfer", "params": {"edges": [[-10, 17.82, 16.4]], "distance": "1.6 mm", "distance2": "1 mm", "body": "D1_keeper",
             "name": "Keeper_front_top_chamfer"}})
cmds.append({"command": "appearance.assign", "params": {"bodies": ["D1_keeper"], "color": "#d08a2c"}})

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "cradle_script.json")
json.dump({"commands": cmds}, open(out, "w", encoding="utf8"), ensure_ascii=False, indent=1)
print(out, len(cmds))
