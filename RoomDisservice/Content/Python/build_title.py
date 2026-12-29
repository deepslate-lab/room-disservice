"""Imports the title picture, makes the mirror material, and builds the tiny map behind the title screen."""
import unreal
tools = unreal.AssetToolsHelpers.get_asset_tools()
task = unreal.AssetImportTask()
for k, v in dict(filename=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + "Art/title.png", destination_path="/Game/UI", destination_name="Title", automated=True, replace_existing=True, save=True).items():
    task.set_editor_property(k, v)
tools.import_asset_tasks([task])
pic = unreal.load_asset("/Game/UI/Title")
pic.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
pic.set_editor_property("never_stream", True)
unreal.EditorAssetLibrary.save_asset("/Game/UI/Title")

MIRROR = "/Game/Materials/M_Mirror"
if not unreal.EditorAssetLibrary.does_asset_exist(MIRROR):
    lib = unreal.MaterialEditingLibrary
    mat = tools.create_asset("M_Mirror", "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    uv = lib.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    turn = lib.create_material_expression(mat, unreal.MaterialExpressionCustom, -650, 0)
    turn.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT2)
    turn.set_editor_property("code", "return UV.yx;")
    i = unreal.CustomInput()
    i.set_editor_property("input_name", "UV")
    turn.set_editor_property("inputs", [i])
    lib.connect_material_expressions(uv, "", turn, "UV")
    tex = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -350, 0)
    tex.set_editor_property("parameter_name", "Tex")
    tex.set_editor_property("texture", unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    lib.connect_material_expressions(turn, "", tex, "UVs")
    lib.connect_material_property(tex, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(MIRROR)

MAP = "/Game/Maps/Title"
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if unreal.EditorAssetLibrary.does_asset_exist(MAP):
    levels.load_level(MAP)
else:
    levels.new_level(MAP)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, "/Script/RoomDisservice.RDTitleMode"))
unreal.log("ROOM saved=%s title picture=%s mirror=%s" % (levels.save_current_level(), pic.blueprint_get_size_x(), unreal.EditorAssetLibrary.does_asset_exist(MIRROR)))
