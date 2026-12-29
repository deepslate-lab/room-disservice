"""Builds the ghost material and the hotel map from scratch. Run again after editing."""
import unreal

# ---- See-through glowing material for the guests
MAT = "/Game/Materials/M_Ghost"
if not unreal.EditorAssetLibrary.does_asset_exist(MAT):
    lib = unreal.MaterialEditingLibrary
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Ghost", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    colour = lib.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, 0)
    colour.set_editor_property("parameter_name", "Color")
    colour.set_editor_property("default_value", unreal.LinearColor(0.45, 0.75, 0.95, 1))
    rim = lib.create_material_expression(mat, unreal.MaterialExpressionFresnel, -600, 250)
    rim.set_editor_property("exponent", 1.5)
    rim.set_editor_property("base_reflect_fraction", 0.35)
    glow = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 0)
    glow.set_editor_property("const_b", 0.8)
    lib.connect_material_expressions(colour, "", glow, "A")
    lib.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(rim, "", unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MAT)

# ---- One cheap patterned material: two colours in stripes or checks, fixed to the world so it never stretches
SURFACE = "/Game/Materials/M_Surface"
if not unreal.EditorAssetLibrary.does_asset_exist(SURFACE):
    lib = unreal.MaterialEditingLibrary
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset("M_Surface", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())

    def node(kind, x, y, **values):
        e = lib.create_material_expression(mat, kind, x, y)
        for k, v in values.items():
            e.set_editor_property(k, v)
        return e
    a = node(unreal.MaterialExpressionVectorParameter, -900, -300, parameter_name="ColorA", default_value=unreal.LinearColor(0.3, 0.3, 0.3, 1))
    b = node(unreal.MaterialExpressionVectorParameter, -900, -100, parameter_name="ColorB", default_value=unreal.LinearColor(0.2, 0.2, 0.2, 1))
    size = node(unreal.MaterialExpressionScalarParameter, -900, 100, parameter_name="Size", default_value=40.0)
    check = node(unreal.MaterialExpressionScalarParameter, -900, 200, parameter_name="Check", default_value=0.0)
    rough = node(unreal.MaterialExpressionScalarParameter, -300, 300, parameter_name="Rough", default_value=0.8)
    pos = node(unreal.MaterialExpressionWorldPosition, -900, 300)
    code = node(unreal.MaterialExpressionCustom, -550, 100, output_type=unreal.CustomMaterialOutputType.CMOT_FLOAT1,
                code="float2 p = floor((P.xy + 5000.3) / S); return Check > 0.5 ? fmod(p.x + p.y, 2) : fmod(floor((P.x + P.y + 10000.3) / S), 2);")
    inputs = []
    for name in ("P", "S", "Check"):
        i = unreal.CustomInput()
        i.set_editor_property("input_name", name)
        inputs.append(i)
    code.set_editor_property("inputs", inputs)
    lib.connect_material_expressions(pos, "", code, "P")
    lib.connect_material_expressions(size, "", code, "S")
    lib.connect_material_expressions(check, "", code, "Check")
    mix = node(unreal.MaterialExpressionLinearInterpolate, -250, -100)
    lib.connect_material_expressions(a, "", mix, "A")
    lib.connect_material_expressions(b, "", mix, "B")
    lib.connect_material_expressions(code, "", mix, "Alpha")
    lib.connect_material_property(mix, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(SURFACE)


def surface(name, a, b, size, check=False, rough=0.8):
    path = "/Game/Materials/MI_" + name
    lib = unreal.MaterialEditingLibrary
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        inst = unreal.load_asset(path)
    else:
        inst = unreal.AssetToolsHelpers.get_asset_tools().create_asset("MI_" + name, "/Game/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        lib.set_material_instance_parent(inst, unreal.load_asset(SURFACE))
    lib.set_material_instance_vector_parameter_value(inst, "ColorA", unreal.LinearColor(*a, 1))
    lib.set_material_instance_vector_parameter_value(inst, "ColorB", unreal.LinearColor(*b, 1))
    lib.set_material_instance_scalar_parameter_value(inst, "Size", size)
    lib.set_material_instance_scalar_parameter_value(inst, "Check", 1.0 if check else 0.0)
    lib.set_material_instance_scalar_parameter_value(inst, "Rough", rough)
    unreal.EditorAssetLibrary.save_asset(path)
    return inst


WALLPAPER = surface("Wallpaper", (0.10, 0.20, 0.15), (0.13, 0.25, 0.19), 28)
PLUM = surface("Plum", (0.17, 0.08, 0.20), (0.21, 0.10, 0.25), 28)
OCHRE = surface("Ochre", (0.30, 0.17, 0.06), (0.35, 0.21, 0.08), 28)
TILES = surface("Tiles", (0.42, 0.42, 0.40), (0.10, 0.12, 0.13), 45, True, 0.4)
UPRUG = surface("UpRug", (0.07, 0.06, 0.20), (0.10, 0.08, 0.27), 60, True, 0.95)
CARPET = surface("Carpet", (0.22, 0.025, 0.035), (0.27, 0.04, 0.045), 60, True, 0.95)
WOOD = surface("Wood", (0.15, 0.065, 0.025), (0.19, 0.085, 0.035), 18, False, 0.5)
STONE = surface("Stone", (0.09, 0.09, 0.10), (0.13, 0.13, 0.14), 100, True, 0.9)
PLASTER = surface("Plaster", (0.42, 0.37, 0.28), (0.42, 0.37, 0.28), 100)
LINEN = surface("Linen", (0.62, 0.60, 0.55), (0.50, 0.12, 0.13), 30)

MAP = "/Game/Maps/Hotel"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    levels.load_level(MAP)
    for a in actors.get_all_level_actors():
        if not isinstance(a, (unreal.WorldSettings, unreal.Brush)):
            actors.destroy_actor(a)
else:
    levels.new_level(MAP)

CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
GREY = WALLPAPER
DARK = WOOD


def cls(name):
    return unreal.load_class(None, "/Script/RoomDisservice." + name)


def spawn(c, label, loc, yaw=0.0, pitch=0.0):
    a = actors.spawn_actor_from_class(c, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    a.set_actor_label(label)
    return a


def box(label, x0, x1, y0, y1, z0, z1, mat=GREY):
    a = spawn(unreal.StaticMeshActor, label, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    a.static_mesh_component.set_static_mesh(CUBE)
    a.static_mesh_component.set_material(0, mat)
    a.set_actor_scale3d(unreal.Vector((x1 - x0) / 100, (y1 - y0) / 100, (z1 - z0) / 100))
    return a


T = 20      # wall thickness
TOP = 320   # ceiling height
DOOR = 160
LINTEL = 235


def wall_x(label, y, x0, x1, doors=(), z0=0, z1=TOP, mat=None):
    mat = mat or (STONE if z0 < 0 else PLUM if z0 > 0 else GREY)
    """A wall running along X, with door gaps centred on the given x values."""
    at = x0
    for i, d in enumerate(sorted(doors)):
        box("%s_%d" % (label, i), at, d - DOOR / 2, y - T / 2, y + T / 2, z0, z1, mat)
        box("%s_%d_top" % (label, i), d - DOOR / 2, d + DOOR / 2, y - T / 2, y + T / 2, z0 + LINTEL, z1, mat)
        at = d + DOOR / 2
    box(label + "_end", at, x1, y - T / 2, y + T / 2, z0, z1, mat)


def wall_y(label, x, y0, y1, doors=(), z0=0, z1=TOP, mat=None):
    mat = mat or (STONE if z0 < 0 else PLUM if z0 > 0 else GREY)
    at = y0
    for i, d in enumerate(sorted(doors)):
        box("%s_%d" % (label, i), x - T / 2, x + T / 2, at, d - DOOR / 2, z0, z1, mat)
        box("%s_%d_top" % (label, i), x - T / 2, x + T / 2, d - DOOR / 2, d + DOOR / 2, z0 + LINTEL, z1, mat)
        at = d + DOOR / 2
    box(label + "_end", x - T / 2, x + T / 2, at, y1, z0, z1, mat)


def slab(label, x0, x1, y0, y1, z0, z1, mat, holes=()):
    """A floor with rectangular holes in it."""
    xs = sorted({x0, x1, *[min(max(v, x0), x1) for h in holes for v in h[:2]]})
    ys = sorted({y0, y1, *[min(max(v, y0), y1) for h in holes for v in h[2:]]})
    n = 0
    for ya, yb in zip(ys, ys[1:]):
        run = None
        for xa, xb in zip(xs, xs[1:]):
            mx, my = (xa + xb) / 2, (ya + yb) / 2
            open_here = any(h[0] < mx < h[1] and h[2] < my < h[3] for h in holes)
            if open_here:
                run = None
            elif run is None:
                run = box("%s_%d" % (label, n), xa, xb, ya, yb, z0, z1, mat)
                run_x0 = xa
                n += 1
            else:
                actors.destroy_actor(run)
                run = box("%s_%d" % (label, n), run_x0, xb, ya, yb, z0, z1, mat)


def stairs(label, along, start, way, a0, a1, base, rise, solid_from, count=14, run=40):
    """Steps along x or y, going from `start` in direction `way`. Each is solid down to `solid_from`."""
    for i in range(count):
        p, q = sorted((start + way * run * i, start + way * run * (i + 1)))
        top = base + rise * (i + 1)
        if top <= solid_from + 1:
            continue
        if along == "x":
            box("%s_%d" % (label, i), p, q, a0, a1, solid_from, top, WOOD)
        else:
            box("%s_%d" % (label, i), a0, a1, p, q, solid_from, top, WOOD)


UP = 340     # the first floor
UTOP = 660
B0 = -350    # the basement
SOUTH = -1580
CHUTE = (-150, -10, -700, -560)
WEST_DOWN = (-1450, -1000, -520, -340)
WEST_UP = (-1396, -1000, -700, -530)
EAST_DOWN = (610, 770, -1440, -880)
EAST_UP = (440, 605, -1440, -1040)

# ---- Ground floor. Lobby on the +X end, a corridor to the west. South: kitchen, dining room, back stairs, bar.
slab("Floor", -1520, 1220, -720, 720, -30, 0, CARPET, (WEST_DOWN, CHUTE))
slab("SouthFloor", -810, 1220, SOUTH - 10, -720, -30, 0, WOOD, (EAST_DOWN,))
slab("Ceiling", -1520, 1220, -720, 720, TOP, UP, PLASTER, (WEST_UP, CHUTE))
slab("SouthCeiling", -810, 1220, SOUTH - 10, -720, TOP, UP, PLASTER, (EAST_UP,))
wall_x("OuterN", 710, -1520, 1220, doors=(130, 960))
wall_x("OuterS", -710, -1520, 1220, doors=(-400, 130, 605, 995))
wall_y("OuterW", -1510, -700, 700)
wall_y("OuterE", 1210, SOUTH, 700, doors=(0,))
wall_x("SouthS", SOUTH, -810, 1220, mat=OCHRE)
wall_y("SouthW", -800, SOUTH, -720, mat=OCHRE)
wall_y("StairW", 430, SOUTH, -720, doors=(-800,), mat=OCHRE)
wall_y("StairE", 780, SOUTH, -720, mat=OCHRE)
GROUND = (-250, -730)
wall_x("CorridorN", 150, -1500, 0, doors=GROUND + (-1210,))
wall_x("CorridorS", -150, -1500, 0, doors=(-350, -1225))
for i, x in enumerate((-490, -970)):
    wall_y("Between_%d" % i, x, 160, 700)
wall_y("LobbyN", 0, 150, 700)
wall_y("LobbyS", 0, -700, -150)
wall_y("KitchenWest", -800, -700, -160)

# ---- Locker room, built on behind the lobby's north wall
slab("LockerFloor", 0, 700, 720, 1200, -30, 0, TILES)
slab("LockerCeiling", 0, 700, 720, 1200, TOP, UP, PLASTER)
wall_y("LockerW", 10, 720, 1200, mat=OCHRE)
wall_y("LockerE", 690, 720, 1200, mat=OCHRE)
wall_x("LockerN", 1190, 0, 700, mat=OCHRE)

# ---- The gym, next to the locker room, and the porch where the van leaves things
slab("GymFloor", 720, 1200, 720, 1270, -30, 0, WOOD)
slab("GymCeiling", 720, 1200, 720, 1270, TOP, UP, PLASTER)
slab("PorchFloor", 1220, 1660, -260, 260, -30, 0, STONE)
slab("PorchRoof", 1220, 1660, -260, 260, TOP, UP, WOOD)
box("PorchN", 1220, 1660, 240, 260, 0, TOP, STONE)
box("PorchS", 1220, 1660, -260, -240, 0, TOP, STONE)
box("PorchE", 1640, 1660, -240, 240, 0, TOP, surface("Night", (0.004, 0.005, 0.014), (0.004, 0.005, 0.014), 100))

# ---- First floor: six bedrooms, a linen cupboard with the laundry chute, a lounge and a door that stays shut
UPPER = (-1210, -730, -250, 230, 710)
wall_x("UpN", 710, -1520, 1220, z0=UP, z1=UTOP)
wall_x("UpS", -710, -1520, 430, z0=UP, z1=UTOP)
wall_x("UpS2", -710, 780, 1220, z0=UP, z1=UTOP)
wall_y("UpW", -1510, -700, 700, z0=UP, z1=UTOP)
wall_y("UpE", 1210, -700, 700, z0=UP, z1=UTOP)
wall_x("UpHallN", 150, -1500, 1200, doors=UPPER + (1075,), z0=UP, z1=UTOP)
wall_x("UpHallS", -150, -1500, 430, doors=(-1225, -560, -100, 265), z0=UP, z1=UTOP)
wall_x("UpHallS2", -150, 780, 1200, doors=(1000,), z0=UP, z1=UTOP)
for i, x in enumerate((-970, -490, -10, 470, 950)):
    wall_y("UpBetween_%d" % i, x, 160, 700, z0=UP, z1=UTOP)
for i, x in enumerate((-800, -320, 100)):
    wall_y("UpSouth_%d" % i, x, -700, -160, z0=UP, z1=UTOP)
wall_y("UpStairW", 430, SOUTH, -150, z0=UP, z1=UTOP)
wall_y("UpStairE", 780, SOUTH, -150, z0=UP, z1=UTOP)
wall_x("UpStairS", SOUTH, 420, 790, z0=UP, z1=UTOP)
slab("Roof", -1520, 1220, -720, 720, UTOP, UTOP + 20, PLASTER)
slab("StairRoof", 420, 790, SOUTH - 10, -720, UTOP, UTOP + 20, PLASTER)
# Thin coverings: carpet upstairs, tiles in the kitchen, and a stone ceiling over the basement
UP_HOLES = (WEST_UP, (CHUTE[0] - 12, CHUTE[1] + 12, CHUTE[2], CHUTE[3] + 12), EAST_UP)
slab("UpCarpet", -1500, 1200, -700, 700, UP, UP + 1, UPRUG, UP_HOLES)
slab("UpStairCarpet", 440, 770, SOUTH + 10, -700, UP, UP + 1, UPRUG, UP_HOLES)
slab("KitchenTiles", -790, -10, -700, -160, 0, 1, TILES, ((CHUTE[0] - 12, CHUTE[1], CHUTE[2], CHUTE[3] + 12),))
slab("BaseCeiling", -1500, 410, -700, 140, -34, -30, STONE, (WEST_DOWN, CHUTE))
slab("CellarCeiling", -90, 770, SOUTH + 10, -720, -34, -30, STONE, (EAST_DOWN,))

# ---- Basement: storage, laundry, boiler room, wine cellar
slab("BasementFloor", -1520, 430, -720, 170, B0 - 30, B0, STONE)
slab("CellarFloor", -110, 790, SOUTH - 10, -720, B0 - 30, B0, STONE)
wall_x("BaseN", 150, -1520, 430, z0=B0, z1=-30)
wall_x("BaseS", -710, -1520, 790, doors=(-400, 210), z0=B0, z1=-30)
slab("SpaFloor", -660, -140, -1290, -720, B0 - 30, B0, TILES)
slab("SpaCeiling", -660, -140, -1290, -720, -34, -30, STONE)
wall_y("BaseW", -1510, -700, 150, z0=B0, z1=-30)
wall_y("BaseE", 420, -700, 150, z0=B0, z1=-30)
wall_y("StorageE", -860, -700, 140, doors=(-430,), z0=B0, z1=-30)
wall_y("LaundryE", 10, -700, 140, doors=(-60,), z0=B0, z1=-30)
wall_x("CellarS", SOUTH, -110, 790, z0=B0, z1=-30)
wall_y("CellarW", -100, SOUTH, -720, z0=B0, z1=-30)
wall_y("CellarE", 430, SOUTH, -720, doors=(-1490,), z0=B0, z1=-30)
wall_y("BackE", 780, SOUTH, -720, z0=B0, z1=-30)

# ---- Two staircases, each going all the way, and the laundry chute
stairs("WestDown", "x", -1450, 1, -520, -340, 0, -25, B0)
stairs("WestUp", "x", -920, -1, -700, -530, 0, UP / 14.0, 0, run=34)
stairs("EastDown", "y", -880, -1, 610, 770, 0, -25, B0)
stairs("EastUp", "y", -880, -1, 440, 605, 0, UP / 14.0, 0)
box("RailWest", WEST_UP[0], WEST_UP[1] + 8, -530, -522, UP, UP + 95, WOOD)
box("RailWestEnd", WEST_UP[1], WEST_UP[1] + 8, -700, -530, UP, UP + 95, WOOD)
box("RailEast", 605, 613, EAST_UP[2], EAST_UP[3] + 8, UP, UP + 95, WOOD)
box("RailEastEnd", 440, 605, EAST_UP[3], EAST_UP[3] + 8, UP, UP + 95, WOOD)
CX0, CX1, CY0, CY1 = CHUTE
for z0, z1, mat in ((0, TOP, GREY),):
    box("ChuteW", CX0 - 12, CX0, CY0, CY1 + 12, z0, z1, mat)
    box("ChuteN", CX0, CX1 + 10, CY1, CY1 + 12, z0, z1, mat)
box("ChuteRimW", CX0 - 12, CX0, CY0, CY1 + 12, UP, UP + 35, WOOD)
box("ChuteRimN", CX0, CX1, CY1, CY1 + 12, UP, UP + 35, WOOD)
box("ChuteRimE", CX1, CX1 + 12, CY0, CY1 + 12, UP, UP + 35, WOOD)
box("ChutePile", CX0 - 20, CX1 + 5, CY0, CY1 + 20, B0, B0 + 28, LINEN)

# ---- Rooms, switches and guests
kinds = (unreal.RDGuestKind.BRIDE, unreal.RDGuestKind.MINER, unreal.RDGuestKind.COLONEL, unreal.RDGuestKind.DIVA, unreal.RDGuestKind.CHEF,
         unreal.RDGuestKind.VAMPIRE, unreal.RDGuestKind.PIRATE, unreal.RDGuestKind.LIBRARIAN, unreal.RDGuestKind.JESTER, unreal.RDGuestKind.MAGICIAN)
FIX = unreal.RDFixtureKind
fixture = cls("RDFixture")
PROP = cls("RDProp")
KIND = unreal.RDPropKind


def prop(kind, loc, yaw=0.0):
    a = spawn(PROP, "Prop", loc, yaw)
    a.set_editor_property("kind", kind)
    return a


def fix(kind, loc, yaw=0.0, room=None):
    a = spawn(fixture, "Fixture", loc, yaw)
    a.set_editor_property("kind", kind)
    if room:
        a.set_editor_property("room", room)
    return a


def sign(label, words, loc, yaw, size, colour=(255, 200, 60)):
    t = spawn(unreal.TextRenderActor, label, loc, yaw=yaw).text_render
    t.set_text(words)
    t.set_world_size(size)
    t.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    t.set_text_render_color(unreal.Color(r=colour[0], g=colour[1], b=colour[2], a=255))


# x, floor height, and which side of the corridor. The first ones open first, so they are the closest to the lobby.
BEDROOMS = [(-250, 0, 1), (-730, 0, 1), (-1210, UP, 1), (230, UP, 1), (-730, UP, 1), (710, UP, 1), (-250, UP, 1), (-560, UP, -1)]
rooms = []
for i, (x, z, side) in enumerate(BEDROOMS):
    def at(dx, dy, dz):
        """A place in the room, turned round for rooms on the other side."""
        return (x + dx * side, side * (430 + dy), z + dz)

    def furniture(label, x0, x1, y0, y1, z0, z1, mat):
        a, b = at(x0, y0, z0), at(x1, y1, z1)
        box("%s_%d" % (label, i), min(a[0], b[0]), max(a[0], b[0]), min(a[1], b[1]), max(a[1], b[1]), a[2], b[2], mat)
    room = spawn(cls("RDRoom"), "Room_%d" % (i + 1), (x, 430 * side, z), yaw=0 if side > 0 else 180)
    room.set_editor_property("number", i + 1)
    rooms.append(room)
    # On the corridor wall, beside the door.
    fix(FIX.LIGHT_SWITCH, at(105, -294, 125), -90 * side, room)
    fix(FIX.THERMOSTAT, at(155, -294, 130), -90 * side, room)
    furniture("Bed", -215, -95, 40, 260, 0, 45, LINEN)
    furniture("Pillow", -195, -115, 210, 255, 45, 60, GREY)
    furniture("Headboard", -220, -90, 260, 269, 0, 105, DARK)
    furniture("Bedside", -80, -35, 220, 265, 0, 50, DARK)
    sign("Number_%d" % i, str(i + 1), at(0, -292, 262), -90 * side, 45)
    prop(KIND.SUITCASE, at(150, 210, 26), 25 * i)
for i, kind in enumerate(kinds):
    guest = spawn(cls("RDGhost"), "Guest_%d" % (i + 1), (1350 + 130 * (i // 5), -160 + 150 * (i % 5), 5))
    guest.set_editor_property("kind", kind)
    guest.set_editor_property("room", rooms[i % len(rooms)])

# The gym, the spa and the bar are rooms as well, boarded up until somebody buys them
for words, number, loc, side, size in (("GYM", 21, (960, 990, 0), 1, (1, 1)), ("SPA", 22, (-400, -990, B0), -1, (1, 1)), ("BAR", 23, (995, -1145, 0), -1, (0.89, 1.55))):
    room = spawn(cls("RDRoom"), words, loc, yaw=0 if side > 0 else 180)
    room.set_editor_property("number", number)
    room.set_actor_scale3d(unreal.Vector(size[0], size[1], 1))
    wall = -710 if side < 0 else 710
    fix(FIX.LIGHT_SWITCH, (loc[0] + 105 * side, wall - 14 * side, loc[2] + 125), -90 * side, room)
    fix(FIX.THERMOSTAT, (loc[0] + 155 * side, wall - 14 * side, loc[2] + 130), -90 * side, room)
    sign("Sign_" + words, words, (loc[0], wall - 12 * side, loc[2] + 262), -90 * side, 30)
for i in range(3):
    prop(KIND.DUMBBELL, (780 + 60 * i, 1190, 40))
box("Treadmill", 1040, 1120, 1000, 1180, 0, 22, STONE)
box("TreadmillPost", 1040, 1120, 1170, 1180, 22, 125, DARK)
box("WeightBench", 780, 830, 900, 1040, 0, 45, LINEN)
box("SpaPoolA", -610, -590, -1230, -1010, B0, B0 + 55, TILES)
box("SpaPoolB", -420, -400, -1230, -1010, B0, B0 + 55, TILES)
box("SpaPoolC", -590, -420, -1030, -1010, B0, B0 + 55, TILES)
box("SpaPoolD", -590, -420, -1230, -1210, B0, B0 + 55, TILES)
box("SpaWater", -590, -420, -1210, -1030, B0, B0 + 38, surface("Water", (0.02, 0.22, 0.25), (0.03, 0.30, 0.32), 14, True, 0.1))
box("SpaBench", -290, -190, -1240, -1190, B0, B0 + 45, DARK)

# Reception
box("Desk", 350, 420, -430, -130, 0, 100, DARK)
fix(FIX.BELL, (385, -200, 103))
prop(KIND.VASE, (385, -390, 125))
prop(KIND.VASE, (-700, -1000, 25))
box("Bench", 230, 480, -690, -640, 0, 45, DARK)
prop(KIND.TRUNK, (1140, -480, 34), 20)
for i in range(3):
    prop(KIND.LUGGAGE, (1080, 200 + 90 * i, 30), 90)

# The reception computer, the security screen and the gong
fix(FIX.COMPUTER, (385, -295, 100), 180)
spawn(cls("RDMonitor"), "Monitor", (18, -300, 175))
fix(FIX.MEETING_BELL, (800, -694, 150), 90)
sign("GongSign", "STAFF MEETINGS", (800, -697, 205), 90, 16)

# Security cameras, high up in the corners
for i, (loc, yaw, pitch) in enumerate((((-30, 130, 285), 190, -18), ((1180, -130, UP + 285), 172, -18), ((-30, -180, 285), 215, -25), ((-20, -180, B0 + 285), 205, -25))):
    a = spawn(fixture, "Camera_%d" % i, loc, yaw, pitch)
    a.set_editor_property("kind", FIX.CAMERA)
    a.set_editor_property("slot", i)

# Floorboards that will not stay down. In the middle of the way, with room to walk round them.
for x, y, z, yaw in ((300, 60, 0, 90), (560, 380, 0, 90), (860, -330, 0, 90), (980, 120, 0, 90), (605, -560, 0, 0), (-180, 20, 0, 90), (-560, -30, 0, 90), (-900, 30, 0, 90), (-1290, 0, 0, 90),
                     (-400, -300, 0, 0), (-300, -900, 0, 90), (150, -900, 0, 90), (605, -790, 0, 0),
                     (-1000, 20, UP, 90), (-420, -30, UP, 90), (30, 30, UP, 90), (480, -20, UP, 90), (880, 20, UP, 90), (690, -700, UP, 0), (-1225, -260, UP, 0)):
    fix(FIX.PLANK, (x, y, z + 1.5), yaw)

# Medical bay, where the staff room was
fix(FIX.MED_BED, (-1360, 400, 0))
box("MedCabinet", -1300, -1100, 660, 698, 0, 190, PLASTER)
sign("MedRules", "PAY FIRST. HEAL LATER.", (-1200, 656, 150), -90, 18, (255, 90, 80))

# Paint shelf in the lobby
box("PaintShelf", 40, 90, 260, 620, 0, 70, DARK)
for i, k in enumerate((KIND.PAINT_RED, KIND.PAINT_RED, KIND.PAINT_BLUE, KIND.PAINT_BLUE, KIND.PAINT_GREEN, KIND.PAINT_GREEN)):
    prop(k, (65, 290 + 60 * i, 90))

# The front door with its sign, and shutters that keep everybody in the lobby until it says open
for y in (-86, 86):
    box("DoorPost", 1192, 1228, y - 6, y + 6, 0, 246, DARK)
box("DoorTop", 1192, 1228, -92, 92, 235, 250, DARK)
for y in (-88, 80):
    box("FrontDoor", 1230, 1322, y, y + 8, 4, 233, CARPET)
fix(FIX.SIGN, (1194, 160, 150), 180)


def gate(kind, loc, yaw, wide, high):
    fix(kind, (loc[0], loc[1], high / 2.0), yaw).set_actor_scale3d(unreal.Vector(0.24, wide / 100.0, high / 100.0))


gate(FIX.HOTEL_GATE, (0, 0), 0, 300, 319)
for x in (130, 605, 995):
    gate(FIX.HOTEL_GATE, (x, -710), 90, DOOR, LINTEL)
gate(FIX.HOTEL_GATE, (960, 710), -90, DOOR, LINTEL)
gate(FIX.LOCKER_GATE, (130, 710), -90, DOOR, LINTEL)
sign("LockerSign", "LOCKER ROOM", (130, 698, 262), -90, 24)

# Locker room: twelve uniforms, a mirror, and everything else you can wear
for i in range(16):
    fix(FIX.LOCKER, ((72 + 50.5 * i, 1156, 0) if i < 12 else (656, 1080 - 50.5 * (i - 12), 0)), -90 if i < 12 else 180).set_editor_property("slot", i)
spawn(cls("RDMirror"), "Mirror", (24, 950, 135))
for i, (words, y, z) in enumerate((("HAIR", 1070, 185), ("HAIR COLOUR", 1070, 145), ("HATS", 830, 185), ("BOTTOMS", 830, 145), ("SKIN", 830, 105))):
    fix(FIX.WARDROBE, (24, y, z)).set_editor_property("slot", i)
    sign("Wear_%d" % i, words, (28, y, z - 12), 0, 7)
box("LockerBench", 300, 560, 900, 945, 0, 45, DARK)
sign("LockerRules", "ONE COLOUR EACH. NO SWAPPING BLOOD-STAINED ONES.", (350, 1178, 240), -90, 18)

# Lobby toys
spawn(cls("RDHoop"), "Hoop", (12, 440, 235))
sign("HoopSign", "LUGGAGE BALL", (13, 440, 300), 0, 16)

# Kitchen
fix(FIX.COOKER, (-62, -400, 0), 180)
box("Counter", -95, -12, -350, -255, 0, 90, DARK)
box("KitchenTable", -620, -440, -470, -390, 0, 85, DARK)
sign("Kitchen", "KITCHEN (ALLEGEDLY)", (-13, -400, 215), 180, 20)

# Dining room
for i, (x, y) in enumerate(((-520, -1250), (-150, -1050), (180, -1330))):
    box("Table_%d" % i, x - 70, x + 70, y - 50, y + 50, 70, 80, LINEN)
    box("TableLeg_%d" % i, x - 10, x + 10, y - 10, y + 10, 0, 70, DARK)
    for dx in (-110, 110):
        prop(KIND.CRATE, (x + dx, y, 31))
prop(KIND.VASE, (-150, -1050, 104))

# Bar
box("BarCounter", 900, 960, -1500, -1150, 0, 105, DARK)
box("BarShelf", 1150, 1190, -1500, -1100, 0, 200, DARK)

# Lounge and broom cupboard upstairs
box("LoungeShelf", 830, 1160, -698, -660, UP, UP + 210, DARK)
box("BroomShelf", 1040, 1190, 650, 698, UP, UP + 120, DARK)

# Laundry
fix(FIX.WASHER, (-560, -560, B0), 45)

# Boiler room: fuse box
fix(FIX.FUSE_BOX, (406, -300, B0 + 140), 180)

# Storage
box("BulbShelf", -1300, -1000, 90, 140, B0, B0 + 90, DARK)
for i in range(4):
    prop(KIND.BULB, (-1270 + 75 * i, 115, B0 + 105))
for level in range(2):
    for i in range(3 - level):
        prop(KIND.CRATE, (-1120 + 65 * (i + level / 2.0), -650, B0 + 31 + 61 * level))
prop(KIND.TRUNK, (-1400, -100, B0 + 34), 40)

# Cellar: racks of bottles
for i in range(3):
    box("Rack_%d" % i, -60 + 150 * i, -20 + 150 * i, -1400, -1000, B0, B0 + 180, DARK)

# Places the Colonel's head likes to hide. None of them is inside anything.
spots = ((-1420, 60, B0 + 30), (-760, 80, B0 + 30), (80, 80, B0 + 30), (330, -1100, B0 + 30), (-720, -1500, 30), (1120, -1450, 30), (1130, -600, 30), (-740, -640, 30), (1130, 300, UP + 30), (-1440, 100, UP + 30), (1140, -300, UP + 30))
for i, s in enumerate(spots):
    spawn(unreal.TargetPoint, "HeadSpot_%d" % i, s)
prop(KIND.HEAD, spots[6])

for i in range(8):
    spawn(unreal.PlayerStart, "Start_%d" % i, (560 + 110 * (i % 4), -480 + 130 * (i // 4), 100), yaw=135)
spawn(cls("RDPlayer"), "Gary", (250, 420, 90), yaw=-60)

# Breakable things: pipes on every floor, and the boiler
for loc, yaw in (((-400, 132, 98), -90), ((-790, -300, 98), 0), ((-785, -900, 98), 0), ((-20, 132, UP + 98), -90), ((445, -400, UP + 98), 0), ((-1492, 0, UP + 98), 0), ((-92, -900, B0 + 98), 0), ((-850, 20, B0 + 98), 0)):
    fix(FIX.PIPE, loc, yaw)
fix(FIX.BOILER, (330, 70, B0), -135)

# Things guests ask for
prop(KIND.CAT, (1130, 300, UP + 30))
for loc, yaw in (((1080, -900, 42), 160), ((850, -1000, 42), 20), ((900, -450, UP + 42), 0)):
    prop(KIND.ARMCHAIR, loc, yaw)
for i in range(4):
    prop(KIND.WINE, (-40 + 150 * (i % 3), -1350 + 200 * (i // 3) + 60 * i, B0 + 205))

# Signs, because the place is now big enough to get lost in
for words, loc, yaw in (("KITCHEN", (-350, -138, 262), 90), ("STAIRS", (-1225, -138, 262), 90), ("MEDICAL BAY", (-1210, 138, 262), -90), ("DINING ROOM", (130, -698, 262), 90), ("BACK STAIRS", (605, -698, 262), 90),                         ("STAIRS", (-1225, -138, UP + 262), 90), ("LINEN", (-100, -138, UP + 262), 90), ("BACK STAIRS", (605, -170, UP + 262), 90), ("LOUNGE", (1000, -138, UP + 262), 90), ("BROOMS", (1075, 138, UP + 262), -90),
                        ("LAUNDRY", (-872, -430, B0 + 262), 180), ("BOILER ROOM", (-2, -60, B0 + 262), 180), ("CELLAR", (210, -698, B0 + 262), 90)):
    sign("Sign", words, loc, yaw, 24)
fix(FIX.SECRET_GATE, (265, -146, UP + 117), 90)
# What was behind it all along: the Previous Manager's office, and where the money went
box("ManagerDesk", 180, 360, -520, -460, UP, UP + 80, DARK)
box("ManagerShelf", 112, 150, -690, -300, UP, UP + 200, DARK)
sign("ShutSign", "DO NOT ENTER", (265, -134, UP + 262), 90, 20, (255, 60, 40))

# ---- Decoration. Nothing here moves, and nothing blocks a doorway.
GOLD = surface("Gold", (0.55, 0.36, 0.07), (0.45, 0.28, 0.05), 6, False, 0.35)
LEAF = surface("Leaf", (0.03, 0.17, 0.05), (0.05, 0.24, 0.07), 9, True, 0.9)
POT = surface("Pot", (0.35, 0.13, 0.06), (0.35, 0.13, 0.06), 50)
RUG = surface("Rug", (0.05, 0.08, 0.20), (0.50, 0.36, 0.10), 34, True, 0.95)
BOOKS = surface("Books", (0.30, 0.05, 0.05), (0.06, 0.14, 0.24), 7, False, 0.8)
PICTURES = [surface("Picture%d" % i, a, b, w, c) for i, (a, b, w, c) in enumerate((
    ((0.05, 0.02, 0.08), (0.45, 0.10, 0.10), 22, False), ((0.02, 0.10, 0.14), (0.40, 0.42, 0.30), 17, True), ((0.10, 0.10, 0.05), (0.02, 0.02, 0.03), 30, False)))]
SHAPES = {n: unreal.load_asset("/Engine/BasicShapes/" + n) for n in ("Sphere", "Cylinder", "Cone")}


def deco(shape, label, loc, size, mat, solid=False, roll=0.0):
    a = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(roll=roll, pitch=0, yaw=0))
    a.set_actor_label(label)
    c = a.static_mesh_component
    c.set_static_mesh(CUBE if shape == "Cube" else SHAPES[shape])
    c.set_material(0, mat)
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    a.set_actor_scale3d(unreal.Vector(*[v / 100.0 for v in size]))
    return a


def painting(i, x, wall_y_at, side, w=70, h=90):
    """Hangs on a wall that runs along X. side is +1 when the room is on the +Y side of it. Every other one is crooked."""
    tilt = (0, 7, -5)[i % 3]
    for depth, grow, mat in ((2, 12, GOLD), (4, 0, PICTURES[i % 3])):
        a = deco("Cube", "Painting_%d" % i, (x, wall_y_at + side * (10 + depth), 175), (w + grow, 4, h + grow), mat)
        a.set_actor_rotation(unreal.Rotator(roll=0, pitch=tilt, yaw=0), False)


def plant(x, y):
    deco("Cylinder", "Pot", (x, y, 22), (42, 42, 44), POT, True)
    for dx, dy, z, r in ((0, 0, 95, 62), (14, 10, 70, 48), (-14, -8, 66, 46), (4, -12, 125, 40)):
        deco("Sphere", "Leaves", (x + dx, y + dy, z), (r, r, r * 1.2), LEAF)


for i, x in enumerate((-480, -960, -1420)):
    painting(i, x, 150, -1)
for i, x in enumerate((-130, -600, -900)):
    painting(i + 3, x, -150, 1)
painting(6, 360, -710, 1, 120, 90)
for x, y in ((60, -660), (1160, -650), (1160, 660), (300, -600), (-1460, 110)):
    plant(x, y)
deco("Cube", "LobbyRug", (680, 160, 1), (640, 330, 2), RUG)
deco("Cube", "CorridorRunner", (-720, 0, 1), (1380, 120, 2), RUG)

# A bookcase behind the desk, and shelves with towels in the laundry
box("Bookcase", 25, 60, -600, -420, 0, 230, DARK)
for i in range(9):
    deco("Sphere", "Treasure", (200 + 45 * (i % 3), -600 + 40 * (i // 3), UP + 14), (60, 60, 40), GOLD)
sign("ManagerNote", "THE HOTEL WAS NEVER HAUNTED. I JUST LOVE THE WORK.", (270, -697, UP + 200), 90, 13)
for i in range(4):
    deco("Cube", "Books_%d" % i, (64, -510, 45 + 52 * i), (14, 160, 34), BOOKS)
box("TowelShelf", -300, -180, 90, 138, B0, B0 + 120, DARK)
for i in range(3):
    prop(KIND.TOWEL, (-280 + 40 * i, 114, B0 + 130))

# A chandelier over the lobby
deco("Cylinder", "Chain", (600, 100, 300), (4, 4, 50), GOLD)
deco("Cylinder", "Ring", (600, 100, 272), (120, 120, 6), GOLD)
import math
for i in range(8):
    turn = math.pi * i / 4
    deco("Cylinder", "Candle", (600 + 52 * math.cos(turn), 100 + 52 * math.sin(turn), 285), (7, 7, 22), LINEN)

# ---- Light: a soft even glow everywhere plus a few warm lamps. No shadows, to keep it fast.
def lamp(x, y, z, strength=3000.0, radius=750.0, colour=(1.0, 0.75, 0.45)):
    a = spawn(unreal.PointLight, "Lamp", (x, y, z))
    c = a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units", unreal.LightUnits.UNITLESS)
    c.set_intensity(strength)
    c.set_attenuation_radius(radius)
    c.set_light_color(unreal.LinearColor(*colour))
    c.set_cast_shadows(False)


for x, y in ((350, 100), (850, 100)):
    lamp(x, y, 260, 4500, 950)
for x in (-250, -750, -1250):
    lamp(x, 0, 260, 1800, 520)
for x in (180, 520):
    lamp(x, 950, 270, 2600, 600)                          # locker room
lamp(-400, -430, 260, 3000, 650, (0.75, 0.9, 1.0))      # kitchen
lamp(-1150, -430, 230, 1200, 450)                         # west stairs
lamp(-1210, 430, 260, 3000, 560, (0.8, 1.0, 0.95))       # medical bay
lamp(1430, 0, 270, 2200, 520, (0.7, 0.8, 1.0))            # porch
lamp(265, -430, UP + 250, 1800, 480, (1.0, 0.8, 0.3))     # the secret office
lamp(-450, -1150, 260, 2600, 750)                         # dining
lamp(100, -1150, 260, 2600, 750)
lamp(995, -1350, 250, 1200, 500, (1.0, 0.35, 0.25))      # bar
lamp(605, -800, 260, 1500, 500)                           # back stairs
for x in (-1250, -750, -250, 250, 750, 1100):
    lamp(x, 0, UP + 260, 1800, 520)
lamp(-1200, -430, UP + 260, 1500, 550)
lamp(-100, -430, UP + 250, 1200, 420)
lamp(605, -500, UP + 260, 1500, 550)
lamp(605, -1300, UP + 260, 1500, 600)
lamp(1000, -430, UP + 260, 1800, 520, (0.6, 0.8, 1.0))
lamp(1075, 430, UP + 250, 900, 400)
for x, y in ((-1150, -200), (-450, -300), (210, -280), (150, -1200), (605, -1450)):
    lamp(x, y, B0 + 250, 1500, 700, (1.0, 0.6, 0.3))

sky = spawn(unreal.SkyLight, "SkyLight", (0, 0, 100)).light_component
sky.set_mobility(unreal.ComponentMobility.MOVABLE)
sky.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
sky.set_editor_property("cubemap", unreal.load_asset("/Engine/EngineResources/GrayLightTextureCube"))
sky.set_editor_property("lower_hemisphere_is_black", False)
sky.set_light_color(unreal.LinearColor(0.75, 0.8, 1.0))
sky.set_intensity(0.55)

post = spawn(unreal.PostProcessVolume, "PostProcess", (0, 0, 0))
post.unbound = True
s = post.settings
s.override_auto_exposure_min_brightness = True
s.override_auto_exposure_max_brightness = True
s.auto_exposure_min_brightness = 1.0
s.auto_exposure_max_brightness = 1.0
s.override_motion_blur_amount = True
s.motion_blur_amount = 0.0
s.override_vignette_intensity = True
s.vignette_intensity = 0.6
post.settings = s

unreal.log("ROOM saved=%s actors=%d cube=%s" % (levels.save_current_level(), len(actors.get_all_level_actors()), unreal.load_asset("/Engine/EngineResources/GrayLightTextureCube") is not None))
