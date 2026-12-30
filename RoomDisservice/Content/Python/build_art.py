"""Brings Art/models (made by Art/tools/convert.py) into the game. Only new or changed models are read again."""
import glob
import os
import unreal

ROOT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
FROM = os.path.join(ROOT, "Art", "models")
lib = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def bring(files, folder):
    tasks = []
    for f in files:
        t = unreal.AssetImportTask()
        for k, v in dict(filename=f, destination_path=folder, destination_name=os.path.basename(f).rsplit(".", 1)[0], automated=True, replace_existing=True, save=False).items():
            t.set_editor_property(k, v)
        t.set_editor_property("async_", False)
        tasks.append(t)
    tools.import_asset_tasks(tasks)


# ---- One cheap material: a picture, a tint and a little grime from below
MAT = "/Game/Materials/M_Art"
if not assets.does_asset_exist(MAT):
    mat = tools.create_asset("M_Art", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    tex = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
    tex.set_editor_property("parameter_name", "Tex")
    tex.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    grey = lib.create_material_expression(mat, unreal.MaterialExpressionDesaturation, -450, 0)
    fade = lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -700, 250)
    fade.set_editor_property("parameter_name", "Fade")
    fade.set_editor_property("default_value", 0.25)
    tint = lib.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -450, 250)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(0.6, 0.57, 0.55, 1))
    mul = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 0)
    rough = lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -200, 250)
    rough.set_editor_property("parameter_name", "Rough")
    rough.set_editor_property("default_value", 0.75)
    glow = lib.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -400, 420)
    glow.set_editor_property("parameter_name", "Glow")
    glow.set_editor_property("default_value", 0.0)
    shine = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -100, 400)
    lib.connect_material_expressions(tex, "RGB", grey, "")
    lib.connect_material_expressions(fade, "", grey, "Fraction")
    lib.connect_material_expressions(grey, "", mul, "A")
    lib.connect_material_expressions(tint, "", mul, "B")
    lib.connect_material_expressions(mul, "", shine, "A")
    lib.connect_material_expressions(glow, "", shine, "B")
    lib.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(shine, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    assets.save_asset(MAT)

packs = {}
for f in sorted(glob.glob(os.path.join(FROM, "T_*.png"))):
    name = os.path.basename(f)[2:-4]
    if not assets.does_asset_exist("/Game/Art/T_" + name):
        bring([f], "/Game/Art")
        assets.save_asset("/Game/Art/T_" + name)
    path = "/Game/Materials/MI_Art_" + name
    inst = unreal.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset("MI_Art_" + name, "/Game/Materials", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    lib.set_material_instance_parent(inst, unreal.load_asset(MAT))
    lib.set_material_instance_texture_parameter_value(inst, "Tex", unreal.load_asset("/Game/Art/T_" + name))
    assets.save_asset(path)
    packs[name] = inst

done = 0
for f in sorted(glob.glob(os.path.join(FROM, "*.obj"))):
    name = os.path.basename(f)[:-4]
    path = "/Game/Art/" + name
    real = os.path.join(ROOT, "Content", "Art", name + ".uasset")
    if os.path.exists(real) and os.path.getmtime(real) > os.path.getmtime(f):
        continue
    bring([f], "/Game/Art")
    mesh = unreal.load_asset(path)
    if not isinstance(mesh, unreal.StaticMesh):
        unreal.log_error("ROOM model did not arrive: " + name)
        continue
    if name[0] in packs:
        for i in range(len(mesh.static_materials)):
            mesh.set_material(i, packs[name[0]])
    body = mesh.get_editor_property("body_setup")
    if body:
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    assets.save_loaded_asset(mesh, False)
    done += 1
    if name in ("_Test", "F_Couch_08", "K_stove_multi", "V_delivery"):
        b = mesh.get_bounding_box()
        unreal.log("ROOM model %s from %s to %s" % (name, b.min, b.max))
    if done % 40 == 0:
        unreal.SystemLibrary.collect_garbage()
unreal.log("ROOM saved=%d models" % done)
