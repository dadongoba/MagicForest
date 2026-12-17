"""Use -nullrhi -ForestCheckPanelState. Does not validate rendering."""
import json
import unreal

result = json.loads(unreal.ForestLanguageChecks.capture_npc_layout_checks())
assert result.get("state_only") and result.get("passed"), result
print("NPC_PANEL_STATE_PASSED")
