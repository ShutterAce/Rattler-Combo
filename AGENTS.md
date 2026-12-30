# Arma Reforger 1.9 Modding Rules (Operation Rattler / SAR Reforger Core)

## Project Conventions
- **Prefix:** All custom scripts, prefabs, configs, and layer entities use the `DXTR_` prefix.
- **Custom Faction:** Patriot (`Configs/EntityCatalog/Patriot/`, `Prefabs/Characters/Factions/Patriot/`, `Prefabs/Groups/Patriot/`).
- **Primary Repos:**
  - `Arland-Operation_Rattler_COMBO` (scenario, layers, triggers, configs, loadouts)
  - `SAR Reforger Core` (core scripts and shared components)
  - `SAR Configurable Respawn` (respawn configuration)
  - `SAR Limited Lives` (limited lives system)
- **Workbench Target:** `ArmaReforgerWorkbench` (1.9). Do not assume 1.8 stable paths.

## Enforce Script & Enfusion Safety Rules
- **Never edit `.meta` files or alter GUID strings** unless explicitly asked—broken GUIDs cascade into missing references across Workbench.
- **Never touch `.git/`, binary assets** (`.edds`, `.xob`, `.ptc`, `.bin`, `.rdb`, `.pak`), **or `logs_*` folders** during searches or audits.
- **Scenario Framework & Groups:**
  - Preserve `SCR_GroupsManagerComponent` and `SCR_CommandingManagerComponent` GUID bindings on the Game Mode entity.
  - Keep `m_aNameOfObjectsToSpawnOnActivation` strings exact when referencing `SpawnAreaAI_*` layers.
  - Always check `m_aEntityLeftActions` before modifying LZ trigger radii so AI layers do not prematurely despawn.
- **Editing Workflow:**
  - Always present a brief plan or diff summary before modifying `.c`, `.et`, `.conf`, or `.layer` files.
  - Use plain `Ctrl+Shift+F` logic or scoped `@file` / `@folder` reads rather than scanning the entire addon tree.
  - Changes will be compiled (`Ctrl+Shift+R`) and playtested (`F5`) inside Enfusion Workbench—do not claim compilation succeeded without Workbench output.