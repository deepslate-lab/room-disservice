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


def wall_x(label, y, x0, x1, doors=(), z0=0, z1=TOP):
    mat = STONE if z0 < 0 else GREY
    """A wall running along X, with door gaps centred on the given x values."""
    at = x0
    for i, d in enumerate(sorted(doors)):
        box("%s_%d" % (label, i), at, d - DOOR / 2, y - T / 2, y + T / 2, z0, z1, mat)
        box("%s_%d_top" % (label, i), d - DOOR / 2, d + DOOR / 2, y - T / 2, y + T / 2, z0 + LINTEL, z1, mat)
        at = d + DOOR / 2
    box(label + "_end", at, x1, y - T / 2, y + T / 2, z0, z1, mat)


def wall_y(label, x, y0, y1, doors=(), z0=0, z1=TOP):
    mat = STONE if z0 < 0 else GREY
    at = y0
    for i, d in enumerate(sorted(doors)):
        box("%s_%d" % (label, i), x - T / 2, x + T / 2, at, d - DOOR / 2, z0, z1, mat)
        box("%s_%d_top" % (label, i), x - T / 2, x + T / 2, d - DOOR / 2, d + DOOR / 2, z0 + LINTEL, z1, mat)
        at = d + DOOR / 2
    box(label + "_end", x - T / 2, x + T / 2, at, y1, z0, z1, mat)


# ---- Ground floor. Lobby on the +X end, a corridor to the west, bedrooms on its +Y side.
HX0, HX1, HY0, HY1 = -1450, -1000, -520, -340   # the stairwell hole
for i, b in enumerate(((-1520, HX0, -720, 720), (HX1, 1220, -720, 720), (HX0, HX1, -720, HY0), (HX0, HX1, HY1, 720))):
    box("Floor_%d" % i, b[0], b[1], b[2], b[3], -30, 0, CARPET)
box("Ceiling", -1520, 1220, -720, 720, TOP, TOP + 20, PLASTER)
wall_x("OuterN", 710, -1520, 1220)
wall_x("OuterS", -710, -1520, 1220)
wall_y("OuterW", -1510, -700, 700)
wall_y("OuterE", 1210, -700, 700)
ROOMX = (-250, -730, -1210)
wall_x("CorridorN", 150, -1500, 0, doors=ROOMX)
wall_x("CorridorS", -150, -1500, 0, doors=(-350, -1225))
for i, x in enumerate((-490, -970)):
    wall_y("Between_%d" % i, x, 160, 700)
wall_y("LobbyN", 0, 150, 700)
wall_y("LobbyS", 0, -700, -150)
wall_y("LaundryWest", -800, -700, -160)

# ---- Basement
B0 = -350
box("BasementFloor", -1520, 20, -720, 170, B0 - 30, B0, STONE)
wall_x("BaseN", 150, -1520, 20, z0=B0, z1=-30)
wall_x("BaseS", -710, -1520, 20, z0=B0, z1=-30)
wall_y("BaseW", -1510, -700, 150, z0=B0, z1=-30)
wall_y("BaseE", 10, -700, 150, z0=B0, z1=-30)
steps = 14
for i in range(steps):
    x0 = HX0 + i * 40
    top = -25 * (i + 1)
    if top > B0:
        box("Step_%d" % i, x0, x0 + 40, HY0, HY1, B0, top, WOOD)

# ---- Rooms, switches and guests
kinds = (unreal.RDGuestKind.BRIDE, unreal.RDGuestKind.MINER, unreal.RDGuestKind.COLONEL)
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


for i, x in enumerate(ROOMX):
    room = spawn(cls("RDRoom"), "Room_%d" % (i + 1), (x, 430, 0))
    room.set_editor_property("number", i + 1)
    # On the corridor wall, beside the door.
    fix(FIX.LIGHT_SWITCH, (x + 105, 136, 125), -90, room)
    fix(FIX.THERMOSTAT, (x + 155, 136, 130), -90, room)
    guest = spawn(cls("RDGhost"), "Guest_%d" % (i + 1), (1350, -120 + 190 * i, 5))
    guest.set_editor_property("kind", kinds[i])
    guest.set_editor_property("room", room)
    # A bed, and a number by the door.
    box("Bed_%d" % i, x - 215, x - 95, 470, 690, 0, 45, LINEN)
    box("Pillow_%d" % i, x - 195, x - 115, 640, 685, 45, 60)
    sign = spawn(unreal.TextRenderActor, "Number_%d" % i, (x, 138, 262), yaw=-90)
    text = sign.text_render
    text.set_text(str(i + 1))
    text.set_world_size(45)
    text.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    text.set_text_render_color(unreal.Color(r=255, g=200, b=60, a=255))
    prop(KIND.SUITCASE, (x + 150, 640, 26), 25 * i)

# Reception
box("Desk", 350, 420, -430, -130, 0, 100, DARK)
fix(FIX.BELL, (385, -200, 103))
prop(KIND.VASE, (385, -390, 125))
prop(KIND.VASE, (600, 600, 25))
box("Bench", 500, 800, 640, 690, 0, 45, DARK)
prop(KIND.TRUNK, (1050, 560, 34), 20)
for i in range(3):
    prop(KIND.LUGGAGE, (1080, 200 + 90 * i, 30), 90)

# Upgrades for sale, on the lobby's south wall
def sign(label, words, loc, yaw, size, colour=(255, 200, 60)):
    t = spawn(unreal.TextRenderActor, label, loc, yaw=yaw).text_render
    t.set_text(words)
    t.set_world_size(size)
    t.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    t.set_text_render_color(unreal.Color(r=colour[0], g=colour[1], b=colour[2], a=255))


sells = ((unreal.RDUpgrade.COFFEE, "COFFEE"), (unreal.RDUpgrade.PILLOWS, "PILLOWS"), (unreal.RDUpgrade.GENERATOR, "GENERATOR"), (unreal.RDUpgrade.GYM, "GYM"), (unreal.RDUpgrade.GLASSES, "GHOST GLASSES"))
for i, (what, words) in enumerate(sells):
    x = 950 - 170 * i
    board = fix(FIX.UPGRADE, (x, -694, 140), 90)
    board.set_editor_property("sells", what)
    sign("Sells_%d" % i, words, (x, -686, 190), 90, 16)
sign("SellsTitle", "SPEND YOUR TIPS WISELY", (610, -696, 235), 90, 34)

# Paint shelf in the lobby
box("PaintShelf", 40, 90, 260, 620, 0, 70, DARK)
for i, k in enumerate((KIND.PAINT_RED, KIND.PAINT_RED, KIND.PAINT_BLUE, KIND.PAINT_BLUE, KIND.PAINT_GREEN, KIND.PAINT_GREEN)):
    prop(k, (65, 290 + 60 * i, 90))

# Laundry
fix(FIX.WASHER, (-660, -560, 0), 45)
for i in range(2):
    prop(KIND.CRATE, (-120, -620 + 75 * i, 31))

# A kitchen corner, sharing the room with the laundry
fix(FIX.COOKER, (-62, -400, 0), 180)
box("Counter", -95, -12, -350, -255, 0, 90, DARK)
sign("Kitchen", "KITCHEN (ALLEGEDLY)", (-13, -400, 215), 180, 20)

# Basement: fuse box, bulbs, junk
fix(FIX.FUSE_BOX, (-4, -300, B0 + 140), 180)
box("BulbShelf", -700, -400, 90, 140, B0, B0 + 90, DARK)
for i in range(4):
    prop(KIND.BULB, (-670 + 75 * i, 115, B0 + 105))
for level in range(2):
    for i in range(3 - level):
        prop(KIND.CRATE, (-420 + 65 * (i + level / 2.0), -620, B0 + 31 + 61 * level))
prop(KIND.TRUNK, (-200, -100, B0 + 34), 40)

# Places the Colonel's head likes to hide
spots = ((-150, -640, B0 + 30), (-1420, 60, B0 + 30), (-700, -640, B0 + 30), (-60, -200, 30), (1130, -640, 30), (650, 600, 80), (-1430, -640, 30), (150, -640, 30))
for i, s in enumerate(spots):
    spawn(unreal.TargetPoint, "HeadSpot_%d" % i, s)
prop(KIND.HEAD, spots[4])

for i in range(8):
    spawn(unreal.PlayerStart, "Start_%d" % i, (560 + 110 * (i % 4), -480 + 130 * (i // 4), 100), yaw=135)
spawn(cls("RDPlayer"), "Gary", (250, 420, 90), yaw=-60)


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
painting(6, 350, 710, -1, 120, 90)
painting(7, 950, 710, -1)
for x, y in ((60, 660), (1160, -650), (1160, 660), (60, -650), (-1460, 110)):
    plant(x, y)
deco("Cube", "LobbyRug", (680, 160, 1), (640, 330, 2), RUG)
deco("Cube", "CorridorRunner", (-720, 0, 1), (1380, 120, 2), RUG)

# A bookcase behind the desk, and shelves with towels in the laundry
box("Bookcase", 25, 60, -600, -240, 0, 230, DARK)
for i in range(4):
    deco("Cube", "Books_%d" % i, (64, -420, 45 + 52 * i), (14, 330, 34), BOOKS)
box("TowelShelf", -560, -440, -200, -162, 0, 120, DARK)
for i in range(3):
    deco("Cube", "Towels_%d" % i, (-540 + 40 * i, -180, 132), (34, 30, 24), LINEN)

# Bedside tables and headboards
for i, x in enumerate(ROOMX):
    box("Headboard_%d" % i, x - 220, x - 90, 690, 699, 0, 105, DARK)
    box("Bedside_%d" % i, x - 80, x - 35, 650, 695, 0, 50, DARK)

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
lamp(-400, -430, 260, 3000, 650, (0.75, 0.9, 1.0))
lamp(-1150, -430, 230, 1200, 450)
lamp(-900, -250, B0 + 250, 1500, 700, (1.0, 0.6, 0.3))
lamp(-250, -300, B0 + 250, 1500, 700, (1.0, 0.6, 0.3))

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
