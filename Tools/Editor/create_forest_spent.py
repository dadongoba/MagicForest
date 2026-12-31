"""Unreal 5.8 Python commandlet. Create a single new opaque material, never overwrite."""
from pathlib import Path
import unreal as u

LIB = u.MaterialEditingLibrary
ASSETS = u.EditorAssetLibrary
FOLDER, NAME = "/Game/Forest/Materials", "M_ForestSpent"
PACKAGE = FOLDER + "/" + NAME
DISK = Path(u.Paths.project_content_dir()).resolve() / "Forest/Materials" / (NAME + ".uasset")


def check(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def build():
    check(not DISK.exists() and not ASSETS.does_asset_exist(PACKAGE), "Already exists: " + PACKAGE)
    white = u.load_asset("/Engine/EngineResources/WhiteSquareTexture")
    check(isinstance(white, u.Texture2D), "Engine white Texture2D unavailable")
    tools = u.AssetToolsHelpers.get_asset_tools()
    mat = tools.create_asset(NAME, FOLDER, u.Material.static_class(), u.MaterialFactoryNew())
    check(mat and mat.get_path_name() == PACKAGE + "." + NAME, "Could not create " + PACKAGE)

    def node(cls, x, y, **props):
        expr = LIB.create_material_expression(mat, cls, x, y)
        check(expr, "Failed to create " + str(cls))
        for key, value in props.items():
            expr.set_editor_property(key, value)
        return expr

    def wire(src, dst, pin):
        check(LIB.connect_material_expressions(src, "", dst, pin), "Failed to connect pin " + pin)

    # Texture RGB is sampled in linear space at the mesh's original UV0.
    surface = node(u.MaterialExpressionTextureSampleParameter2D, -1240, -200,
                   parameter_name="Surface", texture=white)
    weights = node(u.MaterialExpressionConstant3Vector, -1240, 200,
                   constant=u.LinearColor(0.2126, 0.7152, 0.0722, 1.0))
    luma = node(u.MaterialExpressionDotProduct, -920, 0)
    wire(surface, luma, "A")
    wire(weights, luma, "B")
    gain = node(u.MaterialExpressionMultiply, -740, 0, const_b=1.15)
    wire(luma, gain, "A")
    shade = node(u.MaterialExpressionAdd, -550, 0, const_b=0.30)
    wire(gain, shade, "A")
    tint = node(u.MaterialExpressionVectorParameter, -550, 210, parameter_name="Color",
                default_value=u.LinearColor(0.14, 0.105, 0.068, 1.0))
    result = node(u.MaterialExpressionMultiply, -270, 0)
    wire(shade, result, "A")
    wire(tint, result, "B")
    check(LIB.connect_material_property(result, "", u.MaterialProperty.MP_BASE_COLOR), "Base color")
    matte = node(u.MaterialExpressionConstant, -270, 350, r=0.89)
    check(LIB.connect_material_property(matte, "", u.MaterialProperty.MP_ROUGHNESS), "Roughness")
    LIB.recompile_material(mat)
    check("color" in {str(n).lower() for n in LIB.get_vector_parameter_names(mat)}, "Color missing")
    check("surface" in {str(n).lower() for n in LIB.get_texture_parameter_names(mat)}, "Surface missing")
    check(not DISK.exists(), "A package appeared before saving: " + str(DISK))
    check(ASSETS.save_loaded_asset(mat, only_if_is_dirty=False), "Failed to save " + PACKAGE)
    u.log("FOREST_SPENT_CREATED " + mat.get_path_name())


build()
