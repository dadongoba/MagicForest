"""Read-only asset-dependency audit; does not load or save the game map."""
from pathlib import Path
import json
import unreal as u
root=Path(u.Paths.project_dir()).resolve()
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(synchronous_search=True)
start='/Game/DreamscapeSeries/DreamscapeTower/Maps/DemoMap'
options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
seen=set();todo=[start]
while todo:
    package=todo.pop()
    if package in seen or not package.startswith('/Game/'):
        continue
    seen.add(package)
    todo.extend(str(n) for n in registry.get_dependencies(package,options))
patched=[];unpatched=[]
for package in sorted(seen):
    if '/Materials/' not in package or not package.rsplit('/',1)[-1].startswith('M_'):
        continue
    if '/Foliage/' not in package and '/Water/' not in package:
        continue
    asset=u.load_asset(package)
    if not isinstance(asset,u.Material):
        continue
    parameters=[str(p) for p in u.MaterialEditingLibrary.get_texture_parameter_names(asset)]
    needed = {'ForestZoneMask'}
    if '/Foliage/' in package:
        needed.add('ForestPlantField')
    (patched if needed.issubset(parameters) else unpatched).append(package)
result={'map':start,'dependency_packages':len(seen),'patched_foliage_water_masters':patched,
        'unpatched_foliage_water_masters':unpatched,'map_opened':False}
(root/'Saved/ForestZoneMaterialCoverage.json').write_text(json.dumps(result,ensure_ascii=False,indent=2))
print('FOREST_MATERIAL_COVERAGE',json.dumps(result))
