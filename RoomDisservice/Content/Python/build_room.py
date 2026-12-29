"""Builds the grey test room from scratch. Run again after editing to regenerate the map."""
import unreal

MAP = "/Game/Maps/GreyRoom"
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
GREY = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_Gray")
DARK = unreal.load_asset("/Game/LevelPrototyping/Materials/MI_PrototypeGrid_TopDark")
assert GREY and DARK
PLAYER = unreal.load_class(None, "/Script/RoomDisservice.RDPlayer")
PROP = unreal.load_class(None, "/Script/RoomDisservice.RDProp")
KIND = unreal.RDPropKind


def spawn(cls, label, loc, yaw=0.0, pitch=0.0):
    a = actors.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=pitch, yaw=yaw))
    a.set_actor_label(label)
    return a


def block(label, loc, size, mat=GREY):
    """loc is the centre and size the full size, both in cm."""
    a = spawn(unreal.StaticMeshActor, label, loc)
    a.static_mesh_component.set_static_mesh(CUBE)
    a.static_mesh_component.set_material(0, mat)
    a.set_actor_scale3d(unreal.Vector(*[s / 100.0 for s in size]))
    return a


def prop(kind, loc, yaw=0.0):
    a = spawn(PROP, "Prop", loc, yaw)
    a.set_editor_property("kind", kind)
    return a


# Shell: 24 x 16 m. The walls carry on invisibly upwards so nobody is thrown out.
block("Floor", (0, 0, -50), (2600, 1800, 100))
for name, x, y, sx, sy in (("N", 1250, 0, 100, 1800), ("S", -1250, 0, 100, 1800), ("E", 0, 850, 2600, 100), ("W", 0, -850, 2600, 100)):
    block("Wall_" + name, (x, y, 250), (sx, sy, 500), DARK)
    block("Unseen_" + name, (x, y, 1500), (sx, sy, 2000)).set_actor_hidden_in_game(True)

# Balcony with stairs, for throwing people off.
block("Balcony", (-975, -550, 285), (450, 500, 30), DARK)
block("BalconyPost", (-775, -330, 135), (40, 40, 270), DARK)
for i in range(10):
    top = 30 * (i + 1)
    block("Stair_%d" % i, (-1100, 100 - 40 * i, top / 2), (200, 40, top))

# Reception desk with vases.
block("Desk", (650, -520, 50), (80, 420, 100), DARK)
for y in (-660, -520, -380):
    prop(KIND.VASE, (650, y, 125))

# Bowling pins at the end of the room.
for row in range(4):
    for i in range(row + 1):
        prop(KIND.PIN, (950 + 45 * row, (i - row / 2.0) * 50, 41))

# A stack of crates.
for level in range(3):
    for i in range(3 - level):
        prop(KIND.CRATE, (700, 480 + 65 * (i + level / 2.0), 31 + 61 * level))

for x, y, yaw in ((-450, 550, 20), (-250, 620, 70), (0, 560, 130)):
    prop(KIND.SUITCASE, (x, y, 26), yaw)
prop(KIND.TRUNK, (250, 600, 34), 15)

for i in range(8):
    spawn(unreal.PlayerStart, "Start_%d" % i, (-750, -150 + 110 * i, 100))
spawn(PLAYER, "PracticeDummy", (-450, -150, 90), yaw=180)

sun = spawn(unreal.DirectionalLight, "Sun", (0, 0, 1500), yaw=35, pitch=-52).light_component
sun.set_mobility(unreal.ComponentMobility.MOVABLE)
sun.set_intensity(3.5)
sun.set_light_color(unreal.LinearColor(1.0, 0.93, 0.82))
sun.set_editor_property("atmosphere_sun_light", True)
spawn(unreal.SkyAtmosphere, "SkyAtmosphere", (0, 0, 0))
sky = spawn(unreal.SkyLight, "SkyLight", (0, 0, 800)).light_component
sky.set_mobility(unreal.ComponentMobility.MOVABLE)
sky.set_editor_property("real_time_capture", True)
sky.set_intensity(1.3)

post = spawn(unreal.PostProcessVolume, "PostProcess", (0, 0, 0))
post.unbound = True
s = post.settings
s.override_auto_exposure_min_brightness = True
s.override_auto_exposure_max_brightness = True
s.auto_exposure_min_brightness = 1.0
s.auto_exposure_max_brightness = 1.0
s.override_motion_blur_amount = True
s.motion_blur_amount = 0.0
post.settings = s

unreal.log("ROOM saved=%s actors=%d" % (levels.save_current_level(), len(actors.get_all_level_actors())))
