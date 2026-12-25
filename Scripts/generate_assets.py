import unreal as ue

map_path = "/Game/Maps/L_MainOffice"
if ue.EditorAssetLibrary.does_asset_exist(map_path):
    ue.log("FORM_MAP_EXISTS " + map_path)
else:
    ue.EditorAssetLibrary.make_directory("/Game/Maps")
    levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    if not levels.new_level(map_path, False) or not levels.save_current_level():
        raise RuntimeError("Failed to create or save the main office map")
    ue.log("FORM_MAP_SAVED " + map_path)

material_path = "/Game/Materials/M_OfficePaint"
if not ue.EditorAssetLibrary.does_asset_exist(material_path):
    assets = ue.AssetToolsHelpers.get_asset_tools()
    paint = assets.create_asset("M_OfficePaint", "/Game/Materials", ue.Material, ue.MaterialFactoryNew())
    if not paint:
        raise RuntimeError("Failed to create office paint")
    library = ue.MaterialEditingLibrary
    color = library.create_material_expression(paint, ue.MaterialExpressionVectorParameter, -400, 0)
    color.set_editor_property("parameter_name", "Color")
    color.set_editor_property("default_value", ue.LinearColor(0.6, 0.6, 0.6, 1))
    color.set_editor_property("use_custom_primitive_data", True)
    color.set_editor_property("primitive_data_index", 0)
    roughness = library.create_material_expression(paint, ue.MaterialExpressionConstant, -400, 220)
    roughness.set_editor_property("r", 0.82)
    library.connect_material_property(color, "", ue.MaterialProperty.MP_BASE_COLOR)
    library.connect_material_property(roughness, "", ue.MaterialProperty.MP_ROUGHNESS)
    library.recompile_material(paint)
    if not ue.EditorAssetLibrary.save_loaded_asset(paint, False):
        raise RuntimeError("Failed to save office paint")
    ue.log("FORM_MATERIAL_SAVED " + material_path)
else:
    ue.log("FORM_MATERIAL_EXISTS " + material_path)
