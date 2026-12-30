"""Version 5: the bigger hotel, first in plain shapes. Borrows its tools from build_hotel.py."""
import io
import math
import os
import unreal

HERE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Python")
tools = io.open(os.path.join(HERE, "build_hotel.py"), encoding="utf-8").read()
exec(tools[:tools.index("# ---- Ground floor.")].replace('"/Game/Maps/Hotel"', '"/Game/Maps/Hotel5"'))
_ = tools.index("FIX = unreal.RDFixtureKind")
exec(tools[_:tools.index("# x, floor height, and which side")])


# ---- Painted surfaces: pictures from Art/textures, fixed to the world so they never stretch
assets = unreal.EditorAssetLibrary
lib = unreal.MaterialEditingLibrary
making = unreal.AssetToolsHelpers.get_asset_tools()
PICTURE_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Art", "textures")
for f in sorted(os.listdir(PICTURE_DIR)):
    there = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Art", f[:-4] + ".uasset")
    if not os.path.exists(there) or os.path.getmtime(there) < os.path.getmtime(os.path.join(PICTURE_DIR, f)):
        t = unreal.AssetImportTask()
        for k, v in dict(filename=os.path.join(PICTURE_DIR, f), destination_path="/Game/Art", destination_name=f[:-4], automated=True, replace_existing=True, save=False).items():
            t.set_editor_property(k, v)
        t.set_editor_property("async_", False)
        making.import_asset_tasks([t])
        if f == "T_Sky.png":
            unreal.load_asset("/Game/Art/T_Sky").set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        assert assets.save_asset("/Game/Art/" + f[:-4], False), f


def custom(mat, code, size, **pins):
    e = lib.create_material_expression(mat, unreal.MaterialExpressionCustom, -900, 0)
    e.set_editor_property("output_type", size)
    e.set_editor_property("code", code)
    names = []
    for name in pins:
        i = unreal.CustomInput()
        i.set_editor_property("input_name", name)
        names.append(i)
    e.set_editor_property("inputs", names)
    for name, other in pins.items():
        assert lib.connect_material_expressions(other, "", e, name), name
    return e


def expression(mat, kind, **values):
    e = lib.create_material_expression(mat, kind, -1300, 0)
    for k, v in values.items():
        e.set_editor_property(k, v)
    return e


def number(mat, name, value):
    return expression(mat, unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)


def material(name):
    path = "/Game/Art/" + name
    if assets.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
        return mat
    return making.create_asset(name, "/Game/Art", unreal.Material, unreal.MaterialFactoryNew())


F2, F3 = unreal.CustomMaterialOutputType.CMOT_FLOAT2, unreal.CustomMaterialOutputType.CMOT_FLOAT3
if not assets.does_asset_exist("/Game/Art/M_Painted"):
    mat = material("M_Painted")
    where = custom(mat, "float3 n = abs(N); return Fit > 0.5 ? UV : n.z > 0.7 ? P.xy / Wide : float2(n.x > n.y ? P.y : P.x, Base - P.z) / float2(Wide, High);", F2,
                   P=expression(mat, unreal.MaterialExpressionWorldPosition), N=expression(mat, unreal.MaterialExpressionVertexNormalWS), UV=expression(mat, unreal.MaterialExpressionTextureCoordinate),
                   Wide=number(mat, "Wide", 300), High=number(mat, "High", 300), Base=number(mat, "Base", 0), Fit=number(mat, "Fit", 0))
    tex = expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, parameter_name="Tex", texture=unreal.load_asset("/Game/Art/T_WallRoom"))
    assert lib.connect_material_expressions(where, "", tex, "Coordinates") or lib.connect_material_expressions(where, "", tex, "UVs")
    colour = expression(mat, unreal.MaterialExpressionVectorParameter, parameter_name="Color", default_value=unreal.LinearColor(1, 1, 1, 1))
    look = custom(mat, "return Tex * lerp(float3(1, 1, 1), Color, Mask);", F3, Tex=tex, Color=colour, Mask=number(mat, "Mask", 0))
    lib.disconnect_material_expressions(look, "Mask") if hasattr(lib, "disconnect_material_expressions") else None
    assert lib.connect_material_expressions(tex, "A", look, "Mask")
    shine = expression(mat, unreal.MaterialExpressionMultiply)
    lib.connect_material_expressions(look, "", shine, "A")
    lib.connect_material_expressions(number(mat, "Glow", 0), "", shine, "B")
    lib.connect_material_property(look, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(shine, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(number(mat, "Rough", 0.8), "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    assets.save_asset("/Game/Art/M_Painted")
if not assets.does_asset_exist("/Game/Art/M_Sky"):
    mat = material("M_Sky")
    for k, v in dict(blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True, use_translucency_vertex_fog=False).items():
        mat.set_editor_property(k, v)
    where = custom(mat, "float3 d = -V; float up = asin(clamp(d.z, -1, 1)) / 1.5708; return float2(0.5 + atan2(d.y, -d.x) / 6.28319, min(0.78 - 0.78 * up, 0.98));", F2, V=expression(mat, unreal.MaterialExpressionCameraVectorWS))
    tex = expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, parameter_name="Tex", texture=unreal.load_asset("/Game/Art/T_Sky"))
    assert lib.connect_material_expressions(where, "", tex, "Coordinates") or lib.connect_material_expressions(where, "", tex, "UVs")
    lib.connect_material_property(tex, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(expression(mat, unreal.MaterialExpressionConstant, r=1.0), "", unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(mat)
    assets.save_asset("/Game/Art/M_Sky")


def painted(name, wide, high=0, rough=0.8, picture=None, **more):
    path = "/Game/Art/MP_" + name
    inst = unreal.load_asset(path) if assets.does_asset_exist(path) else making.create_asset("MP_" + name, "/Game/Art", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(inst, unreal.load_asset("/Game/Art/M_Painted"))
    lib.set_material_instance_texture_parameter_value(inst, "Tex", unreal.load_asset("/Game/Art/T_" + (picture or name)))
    for k, v in dict(Wide=wide, High=high or wide, Rough=rough, **more).items():
        lib.set_material_instance_scalar_parameter_value(inst, k, v)
    assets.save_asset(path, False)
    return inst


GREY = WALLPAPER = painted("WallGreen", 680, 340)
PLUM = painted("WallPlum", 680, 340)
OCHRE = painted("WallOchre", 680, 340, 0.6)
painted("WallRoom", 680, 340)
STONE_WALL = painted("StoneWall", 340, 340, 0.85, Base=-350)
STONE = painted("StoneFloor", 340, 0, 0.75)
CARPET = painted("Carpet", 240, 0, 0.95)
UPRUG = painted("UpRug", 240, 0, 0.95)
CLOTH = painted("Rug", 170, 0, 0.95)
WOOD = DARK = painted("Wood", 240, 0, 0.55)
TILES = painted("Tiles", 180, 0, 0.35)
PLASTER = painted("Plaster", 520, 0, 0.9)
BRICK, TRIM, SLATES = painted("Brick", 260, 0, 0.9), painted("Trim", 240, 0, 0.8), painted("Slates", 260, 0, 0.6)
GRASS, HEDGE, COBBLES, ROAD = painted("Grass", 520, 0, 0.95), painted("Hedge", 220, 0, 0.95), painted("Cobbles", 330, 0, 0.7), painted("Road", 700, 0, 0.7)
GRAVEL = COBBLES
PANES = [painted("Window%d" % i, 100, Fit=1, Glow=2.2) for i in range(3)]
BULB = painted("Bulb", 100, picture="Plaster", Glow=9.0)
DOORS = surface("Door", (0.20, 0.02, 0.025), (0.24, 0.03, 0.03), 26, False, 0.5)
METAL = surface("Metal", (0.30, 0.32, 0.34), (0.26, 0.28, 0.30), 40, False, 0.3)
PLACEHOLDER = surface("Todo", (0.50, 0.32, 0.05), (0.42, 0.26, 0.04), 20)
NORTH = 945     # outer wall behind the north bedrooms
S = -1245       # outer wall behind the kitchen
SS = -1960      # outer wall behind the gym, the stairs and the bar
E = 2200        # the front of the hotel
W = -3100
HALL = 225      # half the corridor, wall to wall


def wall(along, label, at, a0, a1, doors=(), z0=0, z1=None, mat=None):
    """A wall along x or y at a fixed place. Doors are (centre, width) or (centre, width, height)."""
    z1 = z1 if z1 is not None else {0: TOP, UP: UTOP, B0: -30}[z0]
    mat = mat or (STONE_WALL if z0 < 0 else PLUM if z0 > 0 else GREY)

    def piece(name, p, q, low, high):
        if q - p < 1 or high - low < 1:
            return
        if along == "x":
            box(name, p, q, at - T / 2, at + T / 2, low, high, mat)
        else:
            box(name, at - T / 2, at + T / 2, p, q, low, high, mat)
    p = a0
    for i, d in enumerate(sorted(doors)):
        high = d[2] if len(d) > 2 else LINTEL
        piece("%s_%d" % (label, i), p, d[0] - d[1] / 2, z0, z1)
        piece("%s_%d_top" % (label, i), d[0] - d[1] / 2, d[0] + d[1] / 2, z0 + high, z1)
        p = d[0] + d[1] / 2
    piece(label + "_end", p, a1, z0, z1)


def zone(name, x0, x1, y0, y1, z):
    """Tells somebody who is walking round where they are, and how big it is."""
    a = spawn(unreal.TriggerBox, "Zone_" + name, ((x0 + x1) / 2, (y0 + y1) / 2, z + 150))
    a.set_actor_scale3d(unreal.Vector((x1 - x0) / 200, (y1 - y0) / 200, 1.7))
    a.set_editor_property("tags", ["Zone", "%s   (%.0f x %.0f m)" % (name, (x1 - x0) / 100, (y1 - y0) / 100)])


MESHES = {}


def art(name, loc, yaw=0.0, fit=0.0, solid=True, far=3000.0, pitch=0.0, roll=0.0):
    """A model from the packs. Fit is a scale, or a size in cm along x, y and z (0 keeps the shape). Front is +X."""
    if name not in MESHES:
        m = unreal.load_asset("/Game/Art/" + name)
        assert m, "no model called " + name
        b = m.get_bounding_box()
        MESHES[name] = (m, (b.max.x - b.min.x, b.max.y - b.min.y, b.max.z - b.min.z))
    mesh, real = MESHES[name]
    if isinstance(fit, tuple):
        scale = [f / q if f else 0 for f, q in zip(fit, real)]
        same = next(v for v in scale if v)
        scale = [v or same for v in scale]
    else:
        scale = [fit or 1.0] * 3
    a = actors.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw))
    a.set_actor_label("Art_" + name)
    c = a.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_collision_profile_name("BlockAll" if solid else "NoCollision")
    c.set_cast_shadow(False)
    c.set_editor_property("ld_max_draw_distance", far)
    a.set_actor_scale3d(unreal.Vector(*scale))
    return a


_ = tools.index("def gate(")
exec(tools[_:tools.index("gate(FIX.HOTEL_GATE, (0, 0)")])
_ = tools.index("GOLD = surface")
exec(tools[_:tools.index("for i, x in enumerate((-480, -960, -1420))")])
RUG = CLOTH
WATER = surface("Water", (0.02, 0.22, 0.25), (0.03, 0.30, 0.32), 14, True, 0.1)


W_UP, W_DOWN = (-3090, -2790, -1092, -480), (-2770, -2470, -1092, -480)
E_UP, E_DOWN = (770, 1060, -1762, -1150), (1080, 1380, -1762, -1150)
CHUTE = (-160, -20, -925, -785)
LIFT = (-2415, -2115, -545, -245)
CHUTE_WIDE = (CHUTE[0] - 12, CHUTE[1] + 10, CHUTE[2] - 10, CHUTE[3] + 12)

# ---- Floors and ceilings
slab("Floor", W - 10, 0, S - 10, HALL + 820, -30, 0, CARPET, (W_DOWN, CHUTE, LIFT))
slab("LobbyFloor", 0, E + 10, SS - 10, 900, -30, 0, CARPET, (E_DOWN,))
slab("NorthFloor", 0, E + 10, 900, 1920, -30, 0, TILES)
slab("Ceiling", W - 10, 0, S - 10, HALL + 820, TOP, UP, PLASTER, (W_UP, CHUTE, LIFT))
slab("SouthCeiling", 0, E + 10, SS - 10, -900, TOP, UP, PLASTER, (E_UP,))
slab("NorthCeiling", 0, E + 10, 900, 1920, TOP, UP, PLASTER)
slab("Gallery", 0, 350, -900, 900, TOP, UP, WOOD)
slab("Roof", W - 10, 0, S - 10, NORTH + 10, UTOP, UTOP + 20, PLASTER)
slab("LobbyRoof", 0, E + 10, SS - 10, 910, UTOP, UTOP + 20, PLASTER)
slab("UpRug", W + 10, -10, -HALL + 10, HALL - 10, UP, UP + 1, UPRUG)
slab("UpNorthRug", W + 10, 0, HALL + 10, NORTH - 10, UP, UP + 1, CARPET)
slab("UpSouthRug", -2060, -10, -NORTH + 10, -HALL - 10, UP, UP + 1, CARPET, (CHUTE_WIDE,))
slab("UpStairRug", W + 10, -2470, S + 10, -HALL - 10, UP, UP + 1, UPRUG, (W_UP,))
slab("UpEastRug", 10, E - 10, SS + 10, -910, UP, UP + 1, UPRUG, (E_UP,))
slab("KitchenTiles", -1240, -10, S + 10, -HALL - 10, 0, 1, TILES, (CHUTE_WIDE,))
slab("BaseFloor", W - 10, 0, S - 10, 1055, B0 - 30, B0, STONE)
slab("BaseFloorE", 0, 1400, SS - 10, 235, B0 - 30, B0, STONE)
slab("BaseCeiling", W + 10, 0, S + 10, 1035, -34, -30, STONE, (W_DOWN, CHUTE, LIFT))
slab("BaseCeilingE", 0, 1380, SS + 10, 215, -34, -30, STONE, (E_DOWN,))

# ---- Ground floor, west wing
wall("x", "CorN", HALL, W, 0, ((-360, 200), (-1080, 200), (-1900, 240), (-2730, 200)))
wall("x", "CorS", -HALL, W, 0, ((-625, 240), (-1660, 240), (-2265, 200), (-2780, 240)))
wall("y", "West", W, S, 1045)
wall("x", "SouthW", S, W, 0, mat=OCHRE)
wall("x", "NorthA", NORTH, -1430, 0)
wall("x", "NorthB", 1045, W, -1430)
for i, x in enumerate((-720, -1440, -2360)):
    wall("y", "NRoom%d" % i, x, HALL + 10, 1035 if x < -1000 else NORTH - 10)
wall("y", "KitchenW", -1250, S + 10, -HALL - 10, ((-700, 240),), mat=OCHRE)
wall("y", "DiningW", -2070, S + 10, -HALL - 10, ((-920, 160),), mat=OCHRE)
wall("y", "StairE1", -2460, S + 10, -HALL - 10)
wall("x", "LiftBack", -610, -2450, -2080)

# ---- Ground floor, lobby and everything round it. The lobby is two floors high.
wall("y", "LobbyW", 0, SS, 1610, ((0, 400, 280),))
wall("y", "LobbyWUp", 0, -900, 900, ((0, 400, 280),), z0=UP)
wall("x", "LobbyN", 900, 0, E, ((175, 200), (1550, 400, 280)))
wall("x", "LobbyNUp", 900, 0, E, z0=TOP, z1=UTOP, mat=PLUM)
wall("x", "LobbyS", -900, 0, E, ((375, 200), (1190, 200), (1795, 200)))
wall("x", "LobbySUp", -900, 0, E, ((175, 200),), z0=UP)
box("LobbySBand", 350, E, -910, -890, TOP, UP, PLUM)
wall("y", "Front", E, SS, 1920, ((0, 320, 280),))
wall("y", "FrontUp", E, SS, 900, z0=TOP, z1=UTOP, mat=PLUM)
wall("x", "SouthE", SS, 0, E, mat=OCHRE)
wall("y", "GymE", 750, SS + 10, -910, mat=OCHRE)
wall("y", "BarW", 1390, SS + 10, -910, mat=OCHRE)
wall("y", "LockerE", 900, 910, 1910, mat=OCHRE)
wall("x", "LockerN", 1620, 0, 900, mat=OCHRE)
wall("x", "GamesN", 1910, 890, E, mat=OCHRE)

# ---- First floor
wall("x", "UCorN", HALL, W, 0, ((-360, 200), (-1080, 200), (-1800, 200), (-2520, 200), (-2990, 160)), z0=UP)
wall("x", "UCorS", -HALL, W, 0, ((-315, 200), (-980, 200), (-1700, 200), (-2265, 200), (-2625, 240)), z0=UP)
wall("x", "UNorth", NORTH, W, 0, z0=UP)
wall("x", "USouth", -NORTH, -2460, 0, z0=UP)
wall("y", "UWest", W, S, NORTH, z0=UP)
for i, x in enumerate((-720, -1440, -2160, -2880)):
    wall("y", "UNRoom%d" % i, x, HALL + 10, NORTH - 10, z0=UP)
for i, x in enumerate((-620, -1340, -2060)):
    wall("y", "USRoom%d" % i, x, -NORTH + 10, -HALL - 10, z0=UP)
wall("y", "UStairE", -2460, S, -HALL - 10, z0=UP)
wall("x", "UStairS", S, W, -2450, z0=UP)
wall("x", "ULiftBack", -610, -2450, -2070, z0=UP)
wall("y", "ULoungeE", 750, SS + 10, -910, ((-1030, 200),), z0=UP)
wall("y", "USuiteW", 1390, SS + 10, -910, ((-1030, 160),), z0=UP)
wall("x", "USouthE", SS, 0, E, z0=UP)
wall("y", "ULoungeW", 0, SS, -900, z0=UP)

# ---- Basement
wall("x", "BN", HALL, W, 1070, ((-480, 200),), z0=B0)
wall("x", "BS", S, W, 0, z0=B0)
wall("y", "BW", W, S, HALL, z0=B0)
wall("y", "BStore", -2070, S + 10, HALL - 10, ((0, 240),), z0=B0)
wall("x", "BPassS", -HALL, -2060, 0, ((-625, 240), (-1660, 200)), z0=B0)
wall("y", "BBoiler", -1250, S + 10, -HALL - 10, z0=B0)
wall("y", "BMid", 0, SS, HALL, ((0, 240), (-1060, 200)), z0=B0)
wall("x", "BCellarN", -900, 10, 1060, ((530, 240),), z0=B0)
wall("y", "BCellarE", 1070, SS, HALL, ((-1856, 170),), z0=B0)
wall("x", "BCellarS", SS, 0, 1390, z0=B0)
wall("y", "BStairE", 1390, SS, -1140, z0=B0)
wall("y", "BSpaW", -960, HALL, 1045, z0=B0)
wall("y", "BSpaE", 0, HALL, 1045, z0=B0)
wall("x", "BSpaN", 1045, -970, 10, z0=B0)
wall("x", "BLiftBack", -610, -2450, -2080, z0=B0)
wall("y", "BLiftW", -2440, -600, -HALL, z0=B0)
wall("x", "BLiftN", -HALL, -2450, -2070, ((-2265, 200),), z0=B0)

# ---- Stairs: a grand one in the lobby, and one at each end that goes all the way down
stairs("Grand", "x", 962, -1, 600, 890, 0, 20, 0, count=17, run=36)
for i in range(17):
    box("GrandRail_%d" % i, 962 - 36 * (i + 1), 962 - 36 * i, 592, 600, 0, 20 * (i + 1) + 90, WOOD)
stairs("WestUp", "y", -480, -1, W_UP[0], W_UP[1], 0, 20, 0, count=17, run=36)
stairs("WestDown", "y", -480, -1, W_DOWN[0], W_DOWN[1], 0, -350 / 17.0, B0, count=17, run=36)
stairs("EastUp", "y", -1150, -1, E_UP[0], E_UP[1], 0, 20, 0, count=17, run=36)
stairs("EastDown", "y", -1150, -1, E_DOWN[0], E_DOWN[1], 0, -350 / 17.0, B0, count=17, run=36)
box("GalleryRail", 342, 350, -890, 600, UP, UP + 95, WOOD)
box("RailW", -2790, -2782, -1092, -472, UP, UP + 95, WOOD)
box("RailWEnd", -3090, -2782, -480, -472, UP, UP + 95, WOOD)
box("RailE", 1060, 1068, -1762, -1142, UP, UP + 95, WOOD)
box("RailEEnd", 770, 1068, -1150, -1142, UP, UP + 95, WOOD)
box("GapW", -2790, -2770, -1092, -480, 0, 95, WOOD)
box("GapE", 1060, 1080, -1762, -1150, 0, 95, WOOD)

# ---- Laundry chute and the lift
for name, x0, x1, y0, y1 in (("W", CHUTE[0] - 12, CHUTE[0], CHUTE[2] - 10, CHUTE[3] + 12), ("N", CHUTE[0], CHUTE[1] + 10, CHUTE[3], CHUTE[3] + 12), ("S", CHUTE[0], CHUTE[1] + 10, CHUTE[2] - 10, CHUTE[2]), ("E", CHUTE[1], CHUTE[1] + 10, CHUTE[2], CHUTE[3])):
    box("Chute" + name, x0, x1, y0, y1, 0, TOP, GREY)
    box("ChuteRim" + name, x0, x1, y0, y1, UP, UP + 35, WOOD)
box("ChutePile", CHUTE[0] - 30, CHUTE[1] + 5, CHUTE[2] - 20, CHUTE[3] + 30, B0, B0 + 28, LINEN)
for z in (B0, 0, UP):
    box("LiftFloor", -2450, -2080, -600, -HALL + 10, z - 30, z, METAL)
    box("LiftWallW", -2425, -2415, -600, -HALL - 10, z, z + 300, METAL)
    box("LiftWallE", -2115, -2105, -600, -HALL - 10, z, z + 300, METAL)
    box("LiftWallS", -2425, -2105, -555, -545, z, z + 300, METAL)
    box("LiftPanel", -2119, -2115, -440, -330, z + 80, z + 180, DARK)
    sign("LiftSign", "LIFT  (GOOD LUCK)", (-2265, -HALL + 14, z + 262), 90, 20)
    for i in range(3):
        fix(FIX.LIFT_BUTTON, (-2121, -370, z + 98 + 32 * i), 180).set_editor_property("slot", i)

# ---- Bedrooms
SX, SY = 350 / 230.0, 350 / 270.0
BEDROOMS = [(-360, 0, 1), (-1080, 0, 1), (-360, UP, 1), (-1080, UP, 1), (-1800, UP, 1), (-980, UP, -1), (-1700, UP, -1), (-2520, UP, 1)]
kinds = [getattr(unreal.RDGuestKind, k) for k in "BRIDE MINER COLONEL DIVA CHEF VAMPIRE PIRATE LIBRARIAN JESTER MAGICIAN".split()]
rooms = []
for i, (x, z, side) in enumerate(BEDROOMS):
    def at(dx, dy, dz):
        return (x + dx * side, side * (585 + dy), z + dz)

    def furniture(label, x0, x1, y0, y1, z0, z1, mat):
        a, b = at(x0, y0, z0), at(x1, y1, z1)
        box("%s_%d" % (label, i), min(a[0], b[0]), max(a[0], b[0]), min(a[1], b[1]), max(a[1], b[1]), a[2], b[2], mat)
    room = spawn(cls("RDRoom"), "Room_%d" % (i + 1), (x, 585 * side, z), yaw=0 if side > 0 else 180)
    room.set_actor_scale3d(unreal.Vector(SX, SY, 1))
    room.set_editor_property("number", i + 1)
    rooms.append(room)
    fix(FIX.LIGHT_SWITCH, at(135, -374, 125), -90 * side, room)
    fix(FIX.THERMOSTAT, at(190, -374, 130), -90 * side, room)
    turn = 0 if side > 0 else 180
    art("I_Bed" if i % 3 else "F_Bed_07", at(-240, 212, 0), turn - 90, (244, 150, 0))
    art("F_Nightstand_02", at(-128, 308, 0), turn - 90)
    art("I_Lamp", at(-128, 308, 67), turn, 0.8, False, 1800)
    art("I_Cabinet_1", at(60, 303, 0), turn - 90)
    art("F_Computer_01", at(60, 303, 75), turn - 90, 0.9, False, 2200)
    art("F_Bath_03", at(296, -190, 0), turn + 180, (88, 200, 190))
    art("F_Toilet_03", at(303, -20, 0), turn + 180, 0.95)
    art("I_Plant_1", at(-295, 30, 0), turn)
    art("I_Cabinet_2", at(-300, -140, 0), turn, 0.8)
    art(("I_Jar_1", "I_Teapot", "I_Vinyl_Player")[i % 3], at(-300, -110, 93), turn, 1.0, False, 1500)
    art("I_Painting_%d" % (i % 3 + 1), at(-343, -140, 190), turn, 1.3, False, 2200)
    art(("F_Picture_08", "F_Picture_17", "F_Picture_21")[i % 3], at(-240, 342, 195), turn - 90, 0.9, False, 2200)
    fix(FIX.HIDEOUT, at(304, 120, 0), turn + 180).set_editor_property("slot", i)
    fix(FIX.CHORE, at(-240, 200, 55), turn, room)
    furniture("RoomRug", -120, 200, -120, 140, 0, 2, CLOTH)
    sign("Number_%d" % i, str(i + 1), at(0, -372, 262), -90 * side, 45)
    prop(KIND.SUITCASE, at(180, 290, 26), 25 * i)
    zone("Bedroom %d" % (i + 1), x - 350, x + 350, *sorted((side * 235, side * 935)), z)
for i, kind in enumerate(kinds):
    guest = spawn(cls("RDGhost"), "Guest_%d" % (i + 1), (2400 + 130 * (i // 5), -300 + 150 * (i % 5), 5))
    guest.set_editor_property("kind", kind)
    guest.set_editor_property("room", rooms[i % len(rooms)])

for words, number, x0, x1, y0, y1, z, side in (("GYM", 21, 10, 740, -1950, -910, 0, -1), ("SPA", 22, -950, -10, 235, 1035, B0, 1), ("BAR", 23, 1400, 2190, -1950, -910, 0, -1)):
    room = spawn(cls("RDRoom"), words, ((x0 + x1) / 2, (y0 + y1) / 2, z), yaw=0 if side > 0 else 180)
    room.set_editor_property("number", number)
    room.set_actor_scale3d(unreal.Vector((x1 - x0) / 460.0, (y1 - y0) / 540.0, 1))
    door, face = (x0 + x1) / 2, (y0 if side > 0 else y1) - 24 * side
    fix(FIX.LIGHT_SWITCH, (door + 135 * side, face, z + 125), -90 * side, room)
    fix(FIX.THERMOSTAT, (door + 190 * side, face, z + 130), -90 * side, room)
    sign("Sign_" + words, words, (door, face, z + 262), -90 * side, 36)
    zone(words.capitalize(), x0, x1, y0, y1, z)

# ---- Lobby
box("Desk", 480, 560, 170, 560, 0, 100, DARK)
box("DeskWing", 560, 800, 170, 250, 0, 100, DARK)
fix(FIX.BELL, (520, 300, 103))
fix(FIX.COMPUTER, (520, 420, 100), 180)
prop(KIND.VASE, (720, 210, 125))
spawn(cls("RDMonitor"), "Monitor", (18, 480, 175))
fix(FIX.MEETING_BELL, (1500, -884, 150), 90)
sign("Gong", "STAFF MEETINGS", (1500, -886, 205), 90, 16)
fix(FIX.SIGN, (E - 16, 230, 150), 180)
art("F_Couch_08", (1420, -520, 0), 90, far=6000)
art("F_Couch_08", (1420, -190, 0), -90, far=6000)
art("F_Coffee_Table_03", (1420, -355, 0), 0, far=6000)
art("H_candle_triple", (1420, -355, 49), 0, 0.8, False)
art("F_Couch_11", (2120, 760, 0), 180, far=6000)
art("F_Clock_03", (40, -800, 0), 0, 1.3, far=6000)
art("F_Plants_19", (2110, -810, 0), 90, 0.9, far=7000)
art("F_Plants_19", (1080, 790, 0), -90, 0.8, far=7000)
art("I_Plant_2", (60, 800, 0), 0, 1.0)
art("C_Cafe_Cafe_Cash_Register_1", (700, 210, 100), 90, 0.7, False)
art("C_Cafe_Shelf_1", (45, 600, 0), 0, 1.4)
for i, x in enumerate((700, 900)):
    art("F_Picture_17", (x, -887, 190), 90, 1.1, False, 4500)
for i, y in enumerate((-620, -300, 620)):
    art(("F_Picture_08", "F_Picture_21", "I_Painting_2")[i], (2187, y, 200), 180, 1.4, False, 4500)
deco("Cube", "LobbyRug", (1420, -355, 1.5), (560, 560, 3), RUG)
deco("Cube", "DeskRug", (850, 380, 1.5), (420, 360, 3), RUG)
fix(FIX.TRASH, (2140, -300, 0))
# Two chandeliers
for cx, cy in ((750, -200), (1550, 100)):
    deco("Cylinder", "Chain", (cx, cy, 590), (4, 4, 140), GOLD)
    deco("Cylinder", "Ring", (cx, cy, 520), (190, 190, 8), GOLD)
    for i in range(8):
        t = math.pi * i / 4
        deco("Cylinder", "Candle", (cx + 84 * math.cos(t), cy + 84 * math.sin(t), 536), (9, 9, 28), LINEN)
# The front doors stand open, and shutters keep everybody in until the sign says so
for y in (-168, 160):
    box("FrontDoorWing", E + 12, E + 160, y, y + 8, 4, 276, DOORS)
for x, y, z, yaw, wide, high in ((0, 0, 0, 0, 400, 279), (0, 0, UP, 0, 400, 279), (375, -900, 0, 90, 200, LINTEL), (1190, -900, 0, 90, 200, LINTEL), (1795, -900, 0, 90, 200, LINTEL), (175, -900, UP, 90, 200, LINTEL), (E, 0, 0, 180, 320, 279)):
    fix(FIX.HOTEL_GATE, (x, y, z + high / 2.0), yaw).set_actor_scale3d(unreal.Vector(0.24, wide / 100.0, high / 100.0))
gate(FIX.LOCKER_GATE, (175, 900), -90, 200, LINTEL)
# The race: luggage trolleys, a button and posts to drive past
for i in range(3):
    prop(KIND.CART, (640 + 140 * i, -800, 40))
fix(FIX.RACE_START, (2060, -560, 0), 180)
sign("RaceSign", "TROLLEY RACE", (2187, -560, 262), 180, 22)
for i, (x, y) in enumerate(((1250, -720), (300, -700), (280, 0), (1250, 330), (1960, -420))):
    deco("Cylinder", "RaceSpot", (x, y, 1), (64, 64, 2), GOLD)
    sign("RaceNumber", str(i + 1), (x, y, 3), 0, 40, (40, 10, 10))
box("PaintShelf", 60, 110, -700, -300, 0, 70, DARK)
for i, k in enumerate((KIND.PAINT_RED, KIND.PAINT_RED, KIND.PAINT_BLUE, KIND.PAINT_BLUE, KIND.PAINT_GREEN, KIND.PAINT_GREEN)):
    prop(k, (85, -670 + 62 * i, 90))
for i in range(4):
    prop(KIND.LUGGAGE, (1980 - 80 * i, 830, 30), 0)
prop(KIND.TRUNK, (2110, 600, 34), 90)
spawn(cls("RDHoop"), "Hoop", (922, 1500, 235))
sign("HoopSign", "LUGGAGE BALL", (923, 1500, 300), 0, 16)
spawn(cls("RDPlayer"), "Gary", (1150, 1250, 90), yaw=0)
for words, loc, yaw in (("ROOMS  -  KITCHEN  -  MEDICAL BAY", (14, 0, 300), 0), ("LOCKER ROOM", (175, 886, 262), -90), ("GAMES ROOM", (1550, 886, 300), -90), ("STAIRS", (1190, -886, 262), 90),
                        ("FIRST FLOOR", (14, 0, UP + 300), 0), ("LOUNGE", (175, -886, UP + 262), 90)):
    sign("Sign", words, loc, yaw, 26)

# Locker room
for i in range(16):
    fix(FIX.LOCKER, (100 + 50.5 * i, 1586, 0), -90).set_editor_property("slot", i)
spawn(cls("RDMirror"), "Mirror", (24, 1250, 135))
for i, (words, y, z) in enumerate((("HAIR", 1390, 185), ("HAIR COLOUR", 1390, 145), ("HATS", 1110, 185), ("BOTTOMS", 1110, 145), ("SKIN", 1110, 105))):
    fix(FIX.WARDROBE, (24, y, z)).set_editor_property("slot", i)
    sign("Wear_%d" % i, words, (28, y, z - 12), 0, 7)
box("LockerBench", 350, 700, 1230, 1280, 0, 45, DARK)

# Games room
box("Lane", 2000, 2150, 980, 1880, 0, 3, WOOD)
box("KerbW", 1990, 2000, 1080, 1895, 0, 14, DARK)
box("KerbE", 2150, 2160, 1080, 1895, 0, 14, DARK)
sign("Bowling", "GHOST BOWLING", (2187, 1450, 292), 180, 24, (255, 255, 255))
for row in range(4):
    for k in range(row + 1):
        prop(KIND.PIN, (2075 + 34 * (k - row / 2.0), 1730 + 34 * row, 44), -90)
for i in range(3):
    prop(KIND.BALL, (1940, 1000 + 60 * i, 22))
box("WhackCabinet", 1490, 1760, 1755, 1890, 0, 88, PLUM)
for i in range(6):
    fix(FIX.WHACK, (1545 + 80 * (i % 3), 1790 + 60 * (i // 3), 90), -90).set_editor_property("slot", i)
sign("WhackSign", "WHACK-A-GHOST", (1625, 1893, 215), -90, 24, (120, 220, 255))
fix(FIX.TARGET, (1080, 1896, 150), -90)
fix(FIX.TARGET, (1300, 1896, 235), -90)
sign("TargetSign", "THROW ANYTHING", (1080, 1893, 232), -90, 18)
fix(FIX.SCORES, (2190, 1450, 190), 180)
art("F_Toy_03", (930, 1000, 0), 20, 3.0)
art("F_Couch_11", (960, 1780, 0), 0)
fix(FIX.TRASH, (940, 1650, 0))

# Kitchen: two stoves, room for a queue at each
for i, x in enumerate((-500, -800)):
    fix(FIX.COOKER, (x, -1188, 0), 90).set_editor_property("slot", i)
    art("K_extractorhood", (x, -1200, 215), 90, 0.9, False)
art("K_kitchencounter_straight_B_backsplash", (-650, -1188, 0), 90, (92, 200, 95))
art("K_jar_A_medium", (-690, -1195, 92), 0, 0.8, False, 1500)
art("K_papertowel", (-610, -1200, 92), 0, 0.7, False, 1500)
art("K_kitchencounter_sink", (-330, -1186, 0), 90, (95, 220, 95))
art("K_kitchencounter_straight_B_backsplash", (-960, -1188, 0), 90, (92, 210, 95))
art("K_dishrack_plates", (-960, -1190, 90), 90, 0.9, False, 1800)
for i, (slot, words) in enumerate(((1, "STEAK"), (2, "BURGER"), (3, "HAM"))):
    fix(FIX.FRIDGE, (-1196, -1090 + 94 * i, 0), 0).set_editor_property("slot", slot)
    sign("Fridge", words, (-1236, -1090 + 94 * i, 215), 0, 18, (255, 255, 255))
fix(FIX.DISPENSER, (-1212, -520, 0), 0)
sign("Water", "WATER", (-1236, -520, 190), 0, 18, (120, 200, 255))
art("K_kitchentable_A_large", (-1195, -370, 0), 0, (80, 190, 88))
fix(FIX.DISPENSER, (-1200, -410, 88), 0).set_editor_property("slot", 1)
sign("Coffee", "COFFEE", (-1236, -410, 190), 0, 18, (255, 200, 120))
for i in range(6):
    prop(KIND.CUP, (-1180 + 30 * (i % 2), -338 + 30 * (i // 2), 102))
for x in (-780, -540):
    art("K_kitchentable_A_large", (x, -740, 0), 90, (120, 238, 88))
for i in range(6):
    prop(KIND.PLATE, (-860 + 55 * i, -760 + 40 * (i % 2), 94))
for i in range(2):
    prop(KIND.SALT, (-520 + 60 * i, -715, 104))
    prop(KIND.PEPPER, (-520 + 60 * i, -765, 104))
sign("PrepSign", "PLATES     SALT  &  PEPPER", (-660, -679, 60), 90, 13, (255, 255, 255))
art("K_kitchentable_A_large", (-55, -500, 0), 180, (86, 380, 88))
for i in range(3):
    fix(FIX.BOTTLE_TAP, (-34, -620 + 45 * i, 88), 180).set_editor_property("slot", i)
sign("Drinks", "COCKTAILS", (-13, -575, 190), 180, 18, (255, 120, 200))
for i in range(5):
    prop(KIND.GLASS, (-60, -455 + 32 * i, 105))
fix(FIX.TRASH, (-130, -1185, 0))
art("K_crate_potatoes", (-210, -1180, 0), 90, 0.8)
art("K_menu", (-690, -240, 170), -90, 2.0, False)

# Dining room and the cold store
for i, (x, y) in enumerate(((-1450, -480), (-1850, -480), (-1450, -950), (-1850, -1080))):
    art("I_Table", (x, y, 0), 90)
    for dx in (-45, 45):
        art("I_Chair", (x + dx, y - 88, 0), 90)
        art("I_Chair", (x + dx, y + 88, 0), -90)
    art("H_candle_triple", (x, y, 75), 20 * i, 0.8, False, 2200)
    art("I_Plate", (x + 50, y - 30, 75), 0, 1.0, False, 1500)
prop(KIND.VASE, (-1310, -1190, 27))
fix(FIX.HIDEOUT, (-1310, -300, 0), 180).set_editor_property("slot", 1)
for i, n in enumerate(("steak", "ham", "cheese", "onions", "tomatoes", "lettuce")):
    art("K_crate_" + n, (-2385 + 105 * (i % 3), -1180, 52 * (i // 3)), 90, 0.95)
for i in range(3):
    art("H_ribcage", (-2380 + 110 * i, -1060, 200), 40 * i, 1.3, False)
    deco("Cylinder", "Hook", (-2380 + 110 * i, -1060, 290), (3, 3, 60), METAL)

# Medical bay: three beds, a price list and things nobody should drink
for i in range(3):
    fix(FIX.MED_BED, (-1640 - 260 * i, 900, 0), -90)
    art("H_lantern_hanging", (-1510 - 260 * i, 1000, 170), 0, 0.8, False)
fix(FIX.PRICE_BOARD, (-1458, 640, 180), 180)
art("I_Cabinet_2", (-2300, 480, 0), 0, 1.0)
for i in range(5):
    art("K_jar_%s_medium" % "ABCDA"[i], (-2300, 425 + 28 * i, 116), 0, 0.9, False, 1500)
art("F_Wash_Basin_07", (-2320, 640, 0), 0)
art("H_skull", (-1500, 300, 0), 160, 0.8)
art("I_Couch", (-1660, 292, 0), 90, 0.8)
fix(FIX.TRASH, (-2300, 300, 0))
sign("MedRules", "PAY FIRST. HEAL LATER.", (-1900, 1032, 230), -90, 24, (255, 90, 80))
# Toilets
for i in range(3):
    art("F_Toilet_03", (-2985 + 240 * i, 985, 0), -90)
    box("CubicleWall", -2872 + 240 * i, -2866 + 240 * i, 860, 1035, 15, 210, PLUM)
    art("F_Wash_Basin_07", (-3060, 400 + 130 * i, 0), 0)
art("H_skull_candle", (-3040, 780, 0), 0, 0.7)

# Upstairs
art("C_Cafe_Shelf_1", (-590, -760, UP), 0, 1.4)
art("C_Cafe_Shelf_1", (-590, -580, UP), 0, 1.4)
art("I_Ironing_Board", (-480, -880, UP), 90)
for i in range(6):
    prop(KIND.PILLOW, (-440 + 65 * (i % 3), -420 + 90 * (i // 3), UP + 12), 15 * i)
for i in range(3):
    prop(KIND.TOWEL, (-540, -330 + 45 * i, UP + 20))
sign("PillowSign", "PILLOWS.  NOT  FOR  THROWING.", (-604, -410, UP + 170), 0, 14)
for i in range(4):
    prop(KIND.CRATE, (-3040 + 62 * (i % 2), 880 - 62 * (i // 2), UP + 31))
fix(FIX.HIDEOUT, (-3045, 640, UP), 0)
art("F_Couch_11", (350, -1440, UP), -90)
art("I_Couch", (60, -1650, UP), 0, 0.9)
art("F_Coffee_Table_03", (350, -1600, UP), 0)
art("I_Vinyl_Player", (350, -1600, UP + 49), 0, 0.9, False)
art("C_Cafe_Shelf_1", (90, -1925, UP), 90, 1.5)
art("C_Cafe_Shelf_1", (240, -1925, UP), 90, 1.5)
art("F_Guitar_01", (700, -1300, UP + 60), 90, 1.0, False, pitch=80)
box("PianoBody", 420, 640, -1850, -1700, UP + 60, UP + 95, DARK)
box("PianoKeys", 440, 620, -1700, -1672, UP + 62, UP + 72, LINEN)
for x, y in ((430, -1840), (620, -1840), (525, -1712)):
    box("PianoLeg", x, x + 12, y, y + 12, UP, UP + 60, DARK)
deco("Cube", "LoungeRug", (350, -1560, UP + 2), (520, 460, 3), RUG)
fix(FIX.HIDEOUT, (690, -1500, UP), 180).set_editor_property("slot", 1)
fix(FIX.SECRET_GATE, (1390, -1030, UP + 117), 0)
art("F_Work_Table_06", (1800, -1560, UP), 90, 1.2)
art("F_Chair_PC_04", (1800, -1650, UP), 90)
art("H_crypt", (2050, -1750, UP), 180, 0.5)
art("H_shrine_candles", (1460, -1880, UP), 45, 1.2)
for i in range(9):
    deco("Sphere", "Treasure", (1500 + 45 * (i % 3), -1300 + 40 * (i // 3), UP + 14), (60, 60, 40), GOLD)
sign("ManagerNote", "THE HOTEL WAS NEVER HAUNTED. I JUST LOVE THE WORK.", (1800, -1946, UP + 200), 90, 15)
sign("ShutSign", "DO NOT ENTER", (1376, -1030, UP + 262), 180, 20, (255, 60, 40))

# Basement
fix(FIX.WASHER, (-1050, -1080, B0), 45)
box("TowelShelf", -700, -500, S + 12, -1190, B0, B0 + 120, DARK)
for i in range(3):
    prop(KIND.TOWEL, (-680 + 40 * i, -1212, B0 + 130))
fix(FIX.BOILER, (-1950, -1100, B0), 45)
fix(FIX.FUSE_BOX, (1046, -350, B0 + 140), 180)
box("BulbShelf", -3080, -3030, -300, 0, B0, B0 + 90, DARK)
for i in range(4):
    prop(KIND.BULB, (-3055, -270 + 75 * i, B0 + 105))
for i in range(4):
    box("Rack_%d" % i, 150 + 220 * i, 190 + 220 * i, -1650, -1100, B0, B0 + 180, DARK)
    for k in range(4):
        deco("Cylinder", "Barrel", (170 + 220 * i, -1580 + 120 * k, B0 + 40), (62, 70, 78), WOOD, True)
    prop(KIND.WINE, (170 + 220 * i, -1200 - 90 * i, B0 + 207))
art("H_coffin_decorated", (600, -1870, B0), 0)
art("H_candle_melted", (90, -1000, B0), 0, 1.0, False)
# Spa
for label, x0, x1, y0, y1 in (("W", -720, -700, 530, 920), ("E", -300, -280, 530, 920), ("S", -700, -300, 530, 550), ("N", -700, -300, 900, 920)):
    box("SpaPool" + label, x0, x1, y0, y1, B0, B0 + 55, TILES)
deco("Cube", "SpaWater", (-500, 725, B0 + 38), (400, 350, 4), WATER)
art("H_bench", (-120, 900, B0), 180)
art("I_Plant_2", (-880, 950, B0), -45)
art("F_Bath_03", (-880, 520, B0), 0)
# Generator
box("Generator", 300, 600, -100, 60, B0, B0 + 130, METAL)
box("GeneratorTop", 340, 460, -80, 40, B0 + 130, B0 + 165, DARK)
deco("Cylinder", "Exhaust", (560, -20, B0 + 220), (30, 30, 190), METAL)
sign("GeneratorSign", "DO NOT KICK. IT KICKS BACK.", (450, -104, B0 + 90), -90, 13)
fix(FIX.HIDEOUT, (60, -780, B0), 0)
# Storage: wrapping paper, coffins and other people's belongings
fix(FIX.WRAP_TABLE, (-2700, 160, B0), -90)
sign("WrapSign", "GIFT WRAPPING", (-2700, 211, B0 + 190), -90, 18, (255, 90, 120))
prop(KIND.COFFIN, (-3042, -760, B0 + 30), 90)
prop(KIND.COFFIN, (-3042, -985, B0 + 30), 90)
for level in range(2):
    for i in range(3 - level):
        prop(KIND.CRATE, (-2380 + 65 * (i + level / 2.0), -1190, B0 + 31 + 61 * level))
prop(KIND.TRUNK, (-2200, -1150, B0 + 34), 40)
art("V_box", (-2200, -800, B0), 15, 0.8)
art("I_Storage_Box_1", (-2380, -760, B0), 30, 1.4)
fix(FIX.HIDEOUT, (-3045, -520, B0), 0).set_editor_property("slot", 1)
fix(FIX.HIDEOUT, (-1300, -300, B0), 180)
fix(FIX.HIDEOUT, (-60, -420, B0), 180).set_editor_property("slot", 1)
fix(FIX.HIDEOUT, (-2020, 60, B0), 0)
art("I_Washing_Machine", (-900, -1180, B0), 90)
art("I_Washing_Machine", (-790, -1180, B0), 90)
art("I_Ironing_Board", (-250, -1000, B0), 90)
art("H_bone_C", (-1700, 100, B0), 60, 1.0, False)
# Gym
for i in range(2):
    art("F_ExerciseBike_01", (130 + 150 * i, -1850, 0), 90)
box("Bench", 540, 600, -1700, -1540, 30, 48, LINEN)
box("BenchLeg", 555, 585, -1660, -1580, 0, 30, METAL)
art("I_Mirror", (30, -1400, 0), 0, 1.2)
for i in range(4):
    prop(KIND.DUMBBELL, (690, -1300 + 60 * i, 25))
# Bar
box("BarCounter", 1500, 1570, -1800, -1200, 0, 105, DARK)
box("BarTop", 1490, 1585, -1810, -1190, 105, 112, WOOD)
box("BarShelf", 1402, 1440, -1800, -1200, 0, 130, DARK)
for i in range(10):
    art(("I_Bottle_1", "I_Bottle_2", "C_Cafe_Bottle_with_Coffee_1")[i % 3], (1420, -1770 + 58 * i, 130), 40 * i, 1.0, False, 2200)
for i in range(4):
    art("K_chair_stool", (1640, -1740 + 150 * i, 0), 0, (45, 45, 70))
for x, y in ((1950, -1200), (2020, -1650)):
    art("K_table_round_A_small", (x, y, 0), 0, (110, 110, 78))
    art("I_Chair", (x, y - 95, 0), 90)
    art("I_Chair", (x, y + 95, 0), -90)
    art("H_candle", (x, y, 78), 0, 0.7, False)
fix(FIX.TRASH, (1440, -960, 0))

# Loose boards, always with room to walk round
for x, y, z, yaw in ((600, -350, 0, 90), (1000, 60, 0, 90), (1150, -500, 0, 90), (1700, 420, 0, 90), (180, 120, 0, 90), (1550, 780, 0, 0), (1190, -1050, 0, 0),
                     (-250, 60, 0, 90), (-700, -60, 0, 90), (-1300, 50, 0, 90), (-1750, -70, 0, 90), (-2350, 40, 0, 90), (-2850, -20, 0, 90), (-625, -380, 0, 0), (-1660, -350, 0, 0), (-1900, 330, 0, 0),
                     (180, 200, UP, 90), (-300, -50, UP, 90), (-820, 60, UP, 90), (-1450, -60, UP, 90), (-2050, 50, UP, 90), (-2600, -40, UP, 90), (-2850, 60, UP, 90), (175, -1050, UP, 0),
                     (-900, 40, B0, 90), (-1500, -40, B0, 90)):
    fix(FIX.PLANK, (x, y, z + 1.5), yaw)
for loc, yaw in (((-700, 211, 98), -90), ((-1236, -310, 98), 0), ((-2056, -780, 98), 0), ((-1440, 211, UP + 98), -90), ((14, -650, UP + 98), 0), ((-3086, 100, UP + 98), 0), ((-1200, -211, B0 + 98), 90), ((-3086, -1170, B0 + 98), 0)):
    fix(FIX.PIPE, loc, yaw)
for i, (loc, yaw, pitch) in enumerate((((-30, 190, 285), 190, -14), ((-30, 190, UP + 285), 190, -14), ((-40, -260, 285), 215, -22), ((-30, 190, B0 + 285), 190, -14))):
    a = spawn(fixture, "Camera_%d" % i, loc, yaw, pitch)
    a.set_editor_property("kind", FIX.CAMERA)
    a.set_editor_property("slot", i)
prop(KIND.CAT, (500, -1100, UP + 30))
for loc, yaw in (((980, 700, 45), -100), ((560, -1300, UP + 45), 160), ((-1950, -300, 45), -40)):
    prop(KIND.ARMCHAIR, loc, yaw)

# Places for the head, the cat, a guest playing hide and seek and things that should not be there
spots = ((-3000, 100, B0 + 30), (900, 0, B0 + 30), (100, -1700, 30), (-1300, -700, 30), (-2250, -720, 30), (-2450, 330, 30), (1300, -1800, 30), (2120, -950, 30), (640, -1050, UP + 30), (-2950, 330, UP + 30),
         (-100, -330, UP + 30), (100, -800, UP + 30), (-1330, -1180, B0 + 30), (-150, -300, B0 + 30), (950, -1000, B0 + 30), (3000, 700, 30))
for i, at_ in enumerate(spots):
    spawn(unreal.TargetPoint, "HeadSpot_%d" % i, at_)
prop(KIND.HEAD, spots[9])

# Corridors: pictures, plants and runners
for z in (0, UP):
    deco("Cube", "Runner", (-1550, 0, z + 1.5), (3000, 150, 2), RUG)
    for i, x in enumerate((-720, -1480, -2330) if z == 0 else (-720, -1440, -2160, -2760)):
        art(("I_Painting_1", "F_Picture_17", "I_Painting_3", "F_Picture_08")[(i + z) % 4], (x, 212, z + 170), -90, 1.2, False, 2400, roll=(0, 6, -4)[i % 3])
    for i, x in enumerate((-1150, -1980)):
        art(("F_Plants_15", "I_Plant_1")[i], (x, -180, z), 90, 1.0)
art("H_skull_candle", (-1000, 170, B0), 0, 0.8)
art("H_lantern_standing", (-300, 170, B0), 0, 1.0)

for z, items in ((0, (("KITCHEN", -625, -1), ("DINING ROOM", -1660, -1), ("STAIRS", -2780, -1), ("MEDICAL BAY", -1900, 1), ("TOILETS", -2730, 1))),
                 (UP, (("LINEN", -315, -1), ("STAIRS", -2625, -1), ("BROOMS", -2990, 1))),
                 (B0, (("LAUNDRY", -625, -1), ("BOILER ROOM", -1660, -1), ("SPA", -480, 1)))):
    for words, x, side in items:
        if words != "SPA":
            sign("Sign", words, (x, side * (HALL - 12), z + 262), -90 * side, 24)
sign("Sign", "STORAGE", (-2056, 0, B0 + 262), 0, 24)
sign("Sign", "GENERATOR", (-14, 0, B0 + 262), 180, 24)
sign("Sign", "CELLAR", (530, -886, B0 + 262), 90, 24)

# ---- Outside: a porch, a drive for the truck, graves on one side and a skip on the other
FX, FY = 4700, 2200
slab("Ground", E + 10, FX + 900, -FY - 1200, FY + 1200, -30, 0, GRASS)
box("Porch", E + 10, 2700, -450, 450, 0, 4, STONE)
box("PorchRoof", E + 10, 2700, -450, 450, TOP, TOP + 20, WOOD)
for y in (-430, 430):
    box("PorchPost", 2660, 2690, y - 15, y + 15, 0, TOP, WOOD)
box("Path", 2700, 3500, -200, 200, 0, 3, GRAVEL)
box("Drive", 3500, 4200, -FY - 1200, FY + 1200, 0, 3, ROAD)
for i in range(12):
    x, y = 2620 + 220 * (i % 4), 1000 + 330 * (i // 4)
    art(("H_grave_A", "H_grave_B", "H_grave_A_destroyed", "H_gravestone")[(i * 7) % 4], (x, y, 0), 180, 1.0, far=6000)
    art(("H_gravemarker_A", "H_gravemarker_B")[i % 2], (x + 110, y + 140, 0), 170 + 9 * i, 1.0, far=3500)
sign("GraveSign", "FORMER GUESTS", (2560, 840, 300), -90, 34)
art("H_arch_gate", (2560, 890, 0), 90, 1.0, far=6000)
art("H_crypt", (3000, 2020, 0), -90, 0.8, far=8000)
for x, y, yaw in ((2760, -330, 0), (2760, 330, 0), (3440, -900, 0), (3300, 1060, 0), (4260, 200, 180), (3440, -1900, 0)):
    art("H_post_lantern", (x, y, 0), yaw, 1.3, far=8000)
for i in range(9):
    art(("H_tree_dead_large", "H_tree_dead_medium", "H_tree_pine_orange_large", "H_tree_dead_large_decorated")[i % 4], (4450 + 60 * (i % 3), -1900 + 470 * i, 0), 40 * i, 1.6, far=9000)
for x, y, n in ((2690, 1880, "H_tree_dead_large"), (2640, -2050, "H_tree_dead_medium"), (3150, -2000, "H_tree_pine_yellow_medium"), (2950, 760, "H_tree_dead_small")):
    art(n, (x, y, 0), 60, 1.4, far=9000)
for i in range(18):
    y = -FY + 124 + 248 * i
    if y < FY - 60:
        art("H_fence_broken" if i % 5 == 3 else "H_fence", (FX - 20, y, 0), 0, 1.0, False, 6000)
for i in range(10):
    x = E + 140 + 248 * i
    if not 3360 < x < 4340 and x < FX:
        for y in (-FY + 10, FY - 10):
            art("H_fence", (x, y, 0), 90, 1.0, False, 6000)
for x, y in ((3500, -FY + 60), (4200, -FY + 60), (3500, FY - 60), (4200, FY - 60)):
    art("V_cone", (x, y, 0), 0, 0.7, far=4500)
# Nobody leaves: walls that cannot be seen, which the truck drives straight through
for x0, x1, y0, y1 in ((FX - 20, FX, -FY, FY), (E + 10, FX, FY - 20, FY), (E + 10, FX, -FY, -FY + 20)):
    box("EndOfTheWorld", x0, x1, y0, y1, 0, 400, DARK).set_actor_hidden_in_game(True)
# The skip, next to where the truck stops
for x0, x1, y0, y1 in ((2500, 2900, -1700, -1690), (2500, 2900, -1410, -1400), (2500, 2510, -1690, -1410), (2890, 2900, -1690, -1410)):
    box("Skip", x0, x1, y0, y1, 0, 130, PLUM)
for i, (x, y) in enumerate(((2600, -1560), (2750, -1520), (2820, -1600))):
    art(("K_crate", "V_box", "F_Toilet_03")[i], (x, y, 20), 35 * i, 1.0)
sign("SkipSign", "LOST LUGGAGE", (2700, -1398, 80), 90, 26)
fix(FIX.TRASH, (2640, -390, 4))
art("H_bench_decorated", (2300, 330, 4), 0)
art("H_pumpkin_orange_jackolantern", (2620, 330, 4), 20, 0.8)
art("H_pumpkin_yellow_jackolantern", (2620, -300, 4), -20, 0.7)
art("V_sedan", (4020, 1200, 3), 92, 1.0, far=8000)

# ---- The front of the hotel: brick, lit windows, a slate roof and too many towers
FRONT = E + 40
for y0, y1, z0 in ((-1985, -160, 0), (160, 1935, 0), (-160, 160, 280)):
    box("Brick", E + 10, FRONT, y0, y1, z0, 690, BRICK)
box("BrickN", 0, FRONT, 1922, 1935, 0, 690, BRICK)
box("BrickS", 0, FRONT, -1985, -1972, 0, 690, BRICK)
for z0, z1, out in ((0, 34, 12), (322, 344, 10), (684, 716, 22)):
    for y0, y1 in ((-1985, -455), (455, 1935)) if z0 < 340 else ((-1985, 1935),):
        box("Ledge", FRONT - 2, FRONT + out, y0, y1, z0, z1, TRIM)


def pane(i, x, y, z, wide, high):
    """A window. The light behind it goes out with the power."""
    box("WindowFrame", x - 4, x + 5, y - wide / 2 - 12, y + wide / 2 + 12, z - 10, z + high + 12, TRIM)
    box("WindowSill", x - 4, x + 16, y - wide / 2 - 18, y + wide / 2 + 18, z - 18, z - 6, TRIM)
    box("WindowDark", x + 3, x + 7, y - wide / 2, y + wide / 2, z, z + high, METAL)
    a = box("WindowGlow", x + 5, x + 10, y - wide / 2, y + wide / 2, z, z + high, PANES[(0, 0, 1, 0, 2, 0, 0)[i % 7]])
    a.set_editor_property("tags", ["Glow"])


def slope(label, x, y0, y1, z, long, pitch, mat):
    a = box(label, x - 10, x + 10, y0, y1, z - long / 2, z + long / 2, mat)
    a.set_actor_rotation(unreal.Rotator(roll=0, pitch=pitch, yaw=0), False)


n = 0
for y in (-1420, -1040, -660, 660, 1040, 1420):
    pane(n, FRONT, y, 95, 110, 195)
    pane(n + 2, FRONT, y, 425, 110, 195)
    # Attic windows sticking out of the roof
    box("Dormer", 2080, FRONT, y - 75, y + 75, 716, 905, BRICK)
    box("DormerRoof", 2070, FRONT + 18, y - 92, y + 92, 905, 925, SLATES)
    pane(n + 5, FRONT, y, 750, 90, 130)
    n += 1
slope("Mansard", 2140, -1985, 1935, 860, 380, 31, SLATES)
box("RoofTop", 0, 2060, -1985, 1935, 1010, 1030, SLATES)
for y in (-1985, 1915):
    box("RoofEnd", 0, 2110, y, y + 20, 690, 1015, SLATES)
for y in (-850, 1230):
    box("Chimney", 1900, 2000, y - 60, y + 60, 1000, 1250, BRICK)
    box("ChimneyTop", 1890, 2010, y - 70, y + 70, 1250, 1275, TRIM)
# The middle tower, over the porch
box("Tower", E + 10, 2340, -260, 260, 340, 1120, BRICK)
for z in (690, 1110):
    box("TowerLedge", E + 10, 2356, -276, 276, z, z + 26, TRIM)
for y0, y1 in ((-268, -236), (236, 268)):
    box("TowerCorner", 2300, 2348, y0, y1, 340, 1110, TRIM)
deco("Cone", "TowerRoof", (2230, 0, 1330), (640, 640, 400), SLATES)
c = deco("Cylinder", "ClockRim", (2342, 0, 890), (230, 230, 14), TRIM)
c.set_actor_rotation(unreal.Rotator(roll=0, pitch=90, yaw=0), False)
c = deco("Cylinder", "Clock", (2348, 0, 890), (196, 196, 14), painted("Clock", 100, picture="Plaster", Glow=1.6))
c.set_actor_rotation(unreal.Rotator(roll=0, pitch=90, yaw=0), False)
c.set_editor_property("tags", ["Glow"])
for a, long, wide in ((30, 80, 9), (2.5, 54, 13)):   # five to midnight, always
    t = math.radians(a)
    h = box("ClockHand", 2357, 2361, -wide / 2, wide / 2, -long / 2, long / 2, METAL)
    h.set_actor_location(unreal.Vector(2359, math.sin(t) * long / 2, 890 + math.cos(t) * long / 2), False, False)
    h.set_actor_rotation(unreal.Rotator(roll=a, pitch=0, yaw=0), False)
for i, letter in enumerate("HOTEL"):   # the O has been like that for years
    sign("Hotel", letter, (2352, 190 - 95 * i, 578 if letter != "O" else 550), 0, 130, (255, 60, 40))
for y in (-1985, 1935):
    deco("Cylinder", "Turret", (2215, y, 520), (360, 360, 1040), BRICK, True)
    for z in (330, 700, 1040):
        deco("Cylinder", "TurretLedge", (2215, y, z), (392, 392, 26), TRIM)
    deco("Cone", "TurretRoof", (2215, y, 1290), (470, 470, 480), SLATES)
    for z in (110, 430, 790):
        n += 1
        pane(n, 2392, y, z, 80, 170)
# The porch
for y in (-430, 430):
    box("PorchBase", 2640, 2710, y - 35, y + 35, 0, 40, TRIM)
    box("PorchHead", 2645, 2705, y - 30, y + 30, TOP - 26, TOP, TRIM)
box("PorchEdge", E + 10, 2712, -462, 462, TOP + 20, TOP + 36, TRIM)
box("PorchRail", 2690, 2704, -455, 455, TOP + 86, TOP + 98, TRIM)
for i in range(12):
    deco("Cylinder", "PorchPillar", (2697, -440 + 80 * i, TOP + 61), (16, 16, 52), TRIM)
for i in range(10):
    b = deco("Sphere", "PorchBulb", (2708, -405 + 90 * i, TOP + 4), (13, 13, 13), BULB)
    b.set_editor_property("tags", ["Glow"])
box("RedCarpet", E + 14, 2760, -95, 95, 4, 6, CARPET)
# The garden
for y in (-260, 260):
    box("Hedge", 2830, 3380, y - 28, y + 28, 0, 82, HEDGE)
for y0, y1 in ((-1800, -520), (520, 860)):
    box("HedgeWall", FRONT + 14, FRONT + 70, y0, y1, 0, 72, HEDGE)
for x in (3488, 4200):
    box("Kerb", x, x + 12, -FY - 1200, FY + 1200, 0, 11, TRIM)
deco("Cylinder", "FountainEdge", (3060, -950, 24), (420, 420, 48), TRIM, True)
deco("Cylinder", "FountainWater", (3060, -950, 46), (376, 376, 6), WATER)
deco("Cylinder", "FountainPost", (3060, -950, 90), (54, 54, 180), TRIM, True)
deco("Cylinder", "FountainBowl", (3060, -950, 176), (170, 170, 18), TRIM)
art("H_skull_candle", (3060, -950, 185), 90, 1.6, False, 6000)
slab("GroundN", 0, E + 10, 1935, FY + 1200, -30, 0, GRASS)
slab("GroundS", 0, E + 10, -FY - 1200, -1985, -30, 0, GRASS)
deco("Cube", "Sky", (0, 0, 0), (60000, 60000, 60000), unreal.load_asset("/Game/Art/M_Sky")).static_mesh_component.set_cast_shadow(False)

for name, x0, x1, y0, y1, z in (("Lobby", 10, 2190, -890, 890, 0), ("Gallery", 10, 350, -890, 890, UP), ("Locker room", 10, 890, 910, 1610, 0), ("Games room", 910, 2190, 910, 1900, 0),
                                ("Ground floor corridor", -3090, -10, -215, 215, 0), ("First floor corridor", -3090, -10, -215, 215, UP), ("Kitchen", -1240, -10, -1235, -235, 0), ("Dining room", -2060, -1260, -1235, -235, 0),
                                ("Cold store", -2450, -2080, -1235, -620, 0), ("Medical bay", -2350, -1450, 235, 1035, 0), ("Toilets", -3090, -2370, 235, 1035, 0),
                                ("West stairs", -3090, -2470, -1235, -235, 0), ("West stairs, first floor", -3090, -2470, -1235, -235, UP), ("Back stairs", 760, 1380, -1950, -910, 0), ("Back stairs, first floor", 760, 1380, -1950, -910, UP),
                                ("Linen cupboard", -610, -10, -935, -235, UP), ("Broom cupboard", -3090, -2890, 235, 935, UP), ("Lounge", 10, 740, -1950, -910, UP), ("The Previous Manager's rooms", 1400, 2190, -1950, -910, UP),
                                ("Storage", -3090, -2080, -1235, 215, B0), ("Basement passage", -2060, -10, -215, 215, B0), ("Boiler room", -2060, -1260, -1235, -235, B0), ("Laundry", -1240, -10, -1235, -235, B0),
                                ("Generator room", 10, 1060, -890, 215, B0), ("Wine cellar", 10, 1060, -1950, -910, B0), ("Back stairs, basement", 1080, 1380, -1950, -1150, B0), ("Outside", E + 10, FX - 20, -FY + 20, FY - 20, 0)):
    zone(name, x0, x1, y0, y1, z)

for i in range(8):
    spawn(unreal.PlayerStart, "Start_%d" % i, (1650 + 130 * (i % 4), -60 + 140 * (i // 4), 100), yaw=180)

# ---- Light: the same recipe as before. No shadows.
fog = spawn(unreal.ExponentialHeightFog, "Fog", (3500, 0, 0)).get_component_by_class(unreal.ExponentialHeightFogComponent)
fog.set_editor_property("fog_density", 0.03)
fog.set_editor_property("fog_height_falloff", 0.05)
fog.set_editor_property("start_distance", 1500.0)
fog.set_editor_property("fog_max_opacity", 0.85)
fog.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.02, 0.035, 0.06, 1))


def lamp(x, y, z, strength=3000.0, radius=750.0, colour=(1.0, 0.75, 0.45)):
    c = spawn(unreal.PointLight, "Lamp", (x, y, z)).point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units", unreal.LightUnits.UNITLESS)
    c.set_intensity(strength)
    c.set_attenuation_radius(radius)
    c.set_light_color(unreal.LinearColor(*colour))
    c.set_cast_shadows(False)
    # Lamps are the most expensive thing in the picture, so the far ones go out.
    c.set_editor_property("max_draw_distance", 4500.0 if radius > 1200 else 1900.0)
    c.set_editor_property("max_distance_fade_range", 500.0)


lamp(750, -300, 480, 11000, 1500)
lamp(1550, 200, 480, 11000, 1500)
lamp(175, 0, 270, 2500, 700)
for x in (-400, -1200, -2000, -2800):
    lamp(x, 0, 270, 2600, 750)
    lamp(x, 0, UP + 270, 2600, 750)
lamp(-350, -720, 270, 4500, 900, (0.75, 0.9, 1.0))
lamp(-950, -720, 270, 4500, 900, (0.75, 0.9, 1.0))
lamp(-1660, -720, 270, 4500, 950)
lamp(-2265, -920, 250, 1500, 500, (0.4, 0.7, 1.0))
lamp(-1900, 640, 270, 5000, 950, (0.8, 1.0, 0.95))
lamp(-2730, 640, 270, 3000, 800, (0.7, 0.9, 0.8))
lamp(-2780, -600, 270, 2500, 800)
lamp(-2780, -700, UP + 270, 2500, 800)
lamp(450, 1260, 270, 4500, 900)
lamp(1200, 1400, 270, 4500, 950)
lamp(1850, 1400, 270, 4500, 950, (1.0, 0.5, 0.6))
lamp(1070, -1300, 270, 2800, 850)
lamp(1070, -1400, UP + 270, 2800, 850)
lamp(375, -1430, UP + 270, 4000, 950, (0.7, 0.8, 1.0))
lamp(1795, -1430, UP + 270, 3000, 950, (1.0, 0.8, 0.3))
lamp(-315, -580, UP + 260, 2200, 650)
lamp(-2990, 580, UP + 250, 1000, 450)
for x, y in ((-2580, -200), (-2850, -900), (-1660, -700), (-625, -700), (-1500, 0), (-500, 0), (530, -300), (530, -1400), (1230, -1800)):
    lamp(x, y, B0 + 260, 2200, 850, (1.0, 0.6, 0.3))
for z in (B0, 0, UP):
    lamp(-2265, -400, z + 270, 900, 330)
lamp(2450, 0, 280, 3500, 800)
lamp(3000, 0, 700, 12000, 790, (1.0, 0.7, 0.45))
for y in (-1100, 1100):
    lamp(3330, y, 620, 24000, 1120, (0.55, 0.68, 1.0))   # must not reach into the lobby
for x, y in ((3300, -500), (3300, 700), (2700, 1400), (2700, -1300), (4000, 0), (4000, -1500), (4000, 1500)):
    lamp(x, y, 330, 5000, 1300, (0.45, 0.6, 1.0))

_ = tools.index("sky = spawn(unreal.SkyLight")
exec(tools[_:])
