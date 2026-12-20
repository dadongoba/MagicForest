"""Run using Unreal Python in the matching project, with the editor closed.
Patches a strict material allowlist; makes disk backups before any save.
No map edits, third-party plugin install, or instance deletion.
"""
import json
from pathlib import Path
from datetime import datetime
import shutil
import unreal as u

LIB = u.MaterialEditingLibrary
ROOT = Path(u.Paths.project_dir()).resolve()
REPORT = ROOT / 'Saved/ForestZoneMaterialInstall.json'
STAMP = datetime.now().strftime('%Y%m%d-%H%M%S')
BACKUP = ROOT / 'Saved/ForestZoneMaterialBackups' / STAMP
MATERIALS = {
 '/Game/DreamscapeSeries/SharedResources/Materials/Foliage/M_Tree_GlobalWind_Master': 'foliage',
 '/Game/DreamscapeSeries/SharedResources/Materials/Foliage/M_Plants_Master': 'foliage',
 '/Game/DreamscapeSeries/SharedResources/Materials/Foliage/M_Grass_Master': 'foliage',
 '/Game/DreamscapeSeries/SharedResources/Materials/Foliage/M_FoliageBillboard_Master': 'foliage',
 '/Game/DreamscapeSeries/SharedResources/Materials/Water/M_RiverMaster': 'water',
 '/Game/DreamscapeSeries/SharedResources/Materials/Water/M_Water_Base': 'water',
}
MARKER = 'ForestZoneEnvironment_v2'
COMMON = '''float2 UV=(Position.xy-Bounds.xy)/max(Bounds.z,1.0);
float Inside=step(0.0,UV.x)*step(UV.x,1.0)*step(0.0,UV.y)*step(UV.y,1.0);
float4 S=Texture2DSampleLevel(ZoneMask,ZoneMaskSampler,saturate(UV),0)*Inside*Enabled;
float Seed=Random>0.000001?Random:frac(sin(dot(ObjectPosition.xy,float2(12.9898,78.233)))*43758.5453);
'''
FOLIAGE_COLOR = 'lerp(V, dot(V,float3(.2126,.7152,.0722))*float3(1.15,.68,.24), S.r)'
FOLIAGE_MASK = 'V*step(S.g*DensityEnabled,Seed)*lerp(1.0,.72,S.r)'
WATER_COLOR = 'lerp(V,V*.25+float3(.10,.08,.035),S.b)'
WATER_NORMAL = 'lerp(V,normalize(float3(V.xy*lerp(1.0,2.5,S.a),V.z)),S.a)'


def checked(ok, message):
    if not ok:
        raise RuntimeError(message)


def create(material, cls):
    node = LIB.create_material_expression(material, cls, -700, 0)
    checked(node is not None, 'Could not create ' + str(cls))
    node.set_editor_property('desc', MARKER)
    return node


def connect(source, output, dest, name):
    checked(LIB.connect_material_expressions(source, output, dest, name), 'Cannot wire ' + name)


def inputs(material):
    texture = create(material, u.MaterialExpressionTextureObjectParameter)
    texture.set_editor_property('parameter_name', 'ForestZoneMask')
    # All-black identity texture: no wilt, density loss, turbidity or agitation.
    texture.set_editor_property('texture', u.load_asset('/Engine/EngineResources/Black'))
    checked(texture.get_editor_property('texture') is not None, 'Neutral black texture missing')
    bounds = create(material, u.MaterialExpressionVectorParameter)
    bounds.set_editor_property('parameter_name', 'ForestZoneBounds')
    bounds.set_editor_property('default_value', u.LinearColor(0, 0, 1, 0))
    density = create(material, u.MaterialExpressionScalarParameter)
    density.set_editor_property('parameter_name', 'ForestDensityEnabled')
    density.set_editor_property('default_value', 1.0)
    enabled = create(material, u.MaterialExpressionScalarParameter)
    enabled.set_editor_property('parameter_name', 'ForestZoneEnabled')
    enabled.set_editor_property('default_value', 0.0)
    return {
      'Enabled': enabled, 'ZoneMask': texture, 'Bounds': bounds,
      'Position': create(material, u.MaterialExpressionWorldPosition),
      'ObjectPosition': create(material, u.MaterialExpressionObjectPositionWS),
      'Random': create(material, u.MaterialExpressionPerInstanceRandom),
      'DensityEnabled': density,
    }


def custom(material, shared, original, output, code, output_type):
    n = create(material, u.MaterialExpressionCustom)
    names = ['Original'] + list(shared)
    entries = []
    for name in names:
        entry = u.CustomInput()
        entry.set_editor_property('input_name', name)
        entries.append(entry)
    n.set_editor_property('inputs', entries)
    n.set_editor_property('output_type', output_type)
    n.set_editor_property('description', MARKER)
    n.set_editor_property('code', COMMON + code)
    connect(original, output, n, 'Original')
    for name, node in shared.items():
        connect(node, '', n, name)
    return n


def patch(path, kind):
    m = u.load_asset(path)
    checked(isinstance(m, u.Material), 'Missing material: ' + path)
    installed = any(str(n.get_editor_property('desc')) == MARKER for n in LIB.get_material_expressions(m))
    if installed and (kind == 'water' or 'ForestPlantField' in map(str, LIB.get_texture_parameter_names(m))):
        return {'path': path, 'status': 'already_installed'}
    source = ROOT / ('Content' + path.removeprefix('/Game') + '.uasset')
    backup = BACKUP / source.relative_to(ROOT)
    backup.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, backup)
    attrs = m.get_editor_property('use_material_attributes')
    if installed:
        return save_master(m, path, backup, kind)
    if attrs:
        bridge = u.ForestEnvironmentValidation.create_attribute_bridge(m, kind == 'water')
        checked(len(bridge) == 2, 'Cannot create selective attribute bridge: ' + path)
        getter, setter = bridge
        outputs = LIB.get_material_expression_output_names(getter)
        targets = LIB.get_material_expression_input_names(setter)
        def pin(names, desired):
            normalized = desired.replace(' ', '').lower()
            for name in names:
                if name.replace(' ', '').lower() == normalized:
                    return name
            raise RuntimeError('Missing attribute pin ' + desired + ': ' + str(names))
        edits = [('BaseColor', FOLIAGE_COLOR if kind == 'foliage' else WATER_COLOR, True),
                 ('Roughness', 'lerp(V,.92,S.r)' if kind == 'foliage' else 'lerp(V,.7,S.b)', False)]
        edits += [('OpacityMask', FOLIAGE_MASK, False)] if kind == 'foliage' else [
                  ('Normal', WATER_NORMAL, True), ('Opacity', 'lerp(V,.92,S.b)', False)]
        shared = inputs(m)
        for prop, expression, vector in edits:
            typ = u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1
            code = ('float3' if vector else 'float') + ' V=Original; return ' + expression + ';'
            node = custom(m, shared, getter, pin(outputs, prop), code, typ)
            connect(node, '', setter, pin(targets, prop))
    else:
        # Only wrap existing connections; never guess an unconnected authored constant.
        edits = [(u.MaterialProperty.MP_BASE_COLOR, FOLIAGE_COLOR if kind == 'foliage' else WATER_COLOR, True)]
        if kind == 'foliage':
            edits += [(u.MaterialProperty.MP_OPACITY_MASK, FOLIAGE_MASK, False),
                      (u.MaterialProperty.MP_ROUGHNESS, 'lerp(V,.92,S.r)', False)]
        else:
            edits += [(u.MaterialProperty.MP_NORMAL, WATER_NORMAL, True),
                      (u.MaterialProperty.MP_ROUGHNESS, 'lerp(V,.7,S.b)', False),
                      (u.MaterialProperty.MP_OPACITY, 'lerp(V,.92,S.b)', False)]
        roots = [(prop, expr, vector, LIB.get_material_property_input_node(m, prop),
                  LIB.get_material_property_input_node_output_name(m, prop)) for prop, expr, vector in edits]
        checked(roots[0][3] is not None, 'Base color has no connection: ' + path)
        shared = inputs(m)
        for prop, expr, vector, origin, output in roots:
            if origin is None:
                continue
            typ = u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1
            code = ('float3' if vector else 'float') + ' V=Original; return ' + expr + ';'
            n = custom(m, shared, origin, output, code, typ)
            checked(LIB.connect_material_property(n, '', prop), 'Cannot attach ' + str(prop))
    return save_master(m, path, backup, kind)


def save_master(m, path, backup, kind):
    if kind == 'foliage':
        checked(u.ForestPlantMaterial.upgrade(m), 'Could not upgrade plant expressions: ' + path)
    LIB.recompile_material(m)
    checked(u.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False), 'Save failed: ' + path)
    return {'path': path, 'status': 'saved_needs_shader_validation', 'backup': str(backup)}


rows = []
try:
    # First confirm the whole allowlist exists; no partial changes for a missing asset.
    for asset in MATERIALS:
        checked(u.EditorAssetLibrary.does_asset_exist(asset), 'Missing allowlisted asset: ' + asset)
    for asset, kind in MATERIALS.items():
        rows.append(patch(asset, kind))
except Exception as error:
    rows.append({'error': str(error), 'backups': str(BACKUP)})
    raise
finally:
    REPORT.parent.mkdir(parents=True, exist_ok=True)
    REPORT.write_text(json.dumps(rows, ensure_ascii=False, indent=2), encoding='utf-8')
