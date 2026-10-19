# Operation Rattler (`rattler`)
> Dual-scenario Special Forces mission pack featuring both Classic (1.7) and Escalated (1.9) iterations set on Arland.

---

## Technical Overview

* **Namespace / Prefix:** `DXTR`
* **Target Engine:** Enfusion Engine (Arma Reforger)
* **Framework:** Scenario Framework / Enforce Script (`.c`)

---

## 1. Project Root & Core Files

* **`rattler.gproj`**  
  Main Workbench project file defining dependencies (including `SAR_Reforger_Core`), parameters, and path bindings.
* **`resourceDatabase.rdb`**  
  Workbench internal database tracking compiled assets and meta file paths.
* **`thumbnail.png`**  
  Mod preview image for the Arma Reforger Workshop and scenario browser.
* **`README19.md`**  
  Version-specific documentation and changelog for the 1.9 mission update.

---

## 2. Missions & Worlds (`/Missions/` & `/worlds/`)

### Mission Headers (`/Missions/`)
* **`Arland_Operation_Rattler_17.conf`**  
  Scenario header configuration for the Classic (1.7) mission variant.
* **`Arland_Operation_Rattler_19.conf`**  
  Scenario header configuration for the Escalated (1.9) dynamic night/QRF variant.

### World Entities & Map Layers (`/worlds/MP/`)
* **`Arland_Operation_Rattler_17a.ent`**  
  World file for the 1.7 scenario.
  * **`Arland_Operation_Rattler_17a_Layers/`**  
    Contains area garrisons (`aAirfield.layer`, `aArleville.layer`, etc.), offensive reinforcements (`bOffensiveTroops.layer`), civilian population (`cCivilians.layer`), tasks (`wTasks.layer`), spawn setups (`xSpawnPoints.layer`), and game managers (`zManagers.layer`).
* **`Arland_Operation_Rattler_19a.ent`**  
  World file for the updated 1.9 scenario.
  * **`Arland_Operation_Rattler_19a_Layers/`**  
    Streamlined modular architecture containing global world areas (`a_WORLD_AREAS.layer`) and core system managers (`z_SYSTEM_GLOBAL.layer`).

---

## 3. Scripts (`/scripts/Game/`)

* **`Editor/Enums/DXTR_EEditableEntityLabel.c`**  
  Extends workbench editor labels for custom placeable entities and custom factions.
* **`GameOverScreen/DXTR_GameOverScreenManagerComponent.c`**  
  Handles endgame conditions, victory/failure states, custom debrief screen UI triggers, and screen fade timings.
* **`ScenarioFramework/DXTR_DeleteUnusedSpawnPoints.c`**  
  Utility component that cleans up redundant or unselected spawn points at scenario initialization.

---

## 4. Prefabs (`/Prefabs/`)

### Characters & Loadouts (`/Prefabs/Characters/`)
* **BLUFOR (`/Factions/BLUFOR/US_Army/GreenBerets/`)**  
  Custom suppressed Special Forces unit prefabs including Team Leader (`..._SL_S.et`), RTO (`..._RTO_S.et`), Sharpshooter (`..._Sharpshooter_S.et`), Sapper (`..._Sapper_S.et`), Medic (`..._Medic_S.et`), and Artillery Observer (`..._Artillery.et`).
* **INDFOR (`/Factions/INDFOR/FIA/`)**  
  Specialized FIA leadership and intel units (`Character_FIA_IntelOfficer.et`, `DXTR_Character_FIA_Leader.et`, `DXTR_Character_FIA_NCO.et`).
* **Patriot Faction (`/Factions/Patriot/`)**  
  Full custom faction unit variants including Grenadiers, Medics, Machine Gunners, Riflemen, RTOs, and Sharpshooters with randomized loadout templates (`Character_Patriot_..._Randomized.et`).

### Groups (`/Prefabs/Groups/`)
* **`DXTR_Group_US_SF_Rattler.et`** & **`DXTR_Group_US_GreenBeret_ReconTeam.et`** (`/BLUFOR`) — Player squad and suppressed SF recon team prefabs.
* **`Group_Patriot_...`** (`/Patriot`) — Custom squad compositions for the Patriot faction (Duos, Trios, Fireteams, Recon, Snipers, and Full Squads).
* **`DXTR_Group_FIA_DriverVIP.et`** & **`DXTR_Group_FIA_SentryTeam.et`** (`/INDFOR`) — FIA driver and perimeter sentry teams.
* **`DXTR_Group_USSR_SentryTeam.et`** (`/OPFOR`) — Soviet perimeter sentry team.

### Vehicles (`/Prefabs/Vehicles/`)
* **Wheeled (`/Wheeled/`)**  
  `DXTR_LAV25_base.et` and `DXTR_LAV25_BarnFind.et` with custom turret parts, plus armed UAZ-469 variants (`PKM`, `UK59`) for FIA/OPFOR.
* **Helicopters (`/Helicopters/`)**  
  Custom FIA-skinned helicopter base entities (`Mi8_base_FIA.et`, `UH1H_base_FIA.et`, `UH1H_Skin1_FIA.et`).

### Systems, World & Sound (`/Prefabs/`)
* **`DXTR_PlayerControllerMP_SF.et`** (`/Characters/Core/`) — Player controller entity tailored for Special Forces mechanics.
* **`DXTR_SpawnPoint_US.et`** (`/MP/Spawning/`) — BLUFOR spawn point prefab.
* **`LoadoutManager_DXTR.et`** (`/MP/Managers/Loadouts/`) — Pre-configured loadout manager.
* **`DXTR_Siren_Low.et`** & Structures (`/Structures/`) — Military and fire station alarm sirens (`Firestation_siren_01.et`, `SirenMilitary_E_01.et`).

---

## 5. Configs (`/Configs/`)

* **Entity Catalogs (`/EntityCatalog/`)**  
  Defines catalog entries for `Patriot` and `US` factions covering characters, groups, inventory items, supply containers, vehicles, and tripod weapons.
* **Factions & Identities (`/Factions/`, `/Identities/`, `/Callsigns/`)**  
  `Patriot.conf`, `FactionIdentity_Patriot.conf`, and `Callsigns_Patriot.conf` establishing custom faction definitions, voice/identity pools, and callsign arrays.
* **Loadouts (`/Loadouts/US/GreenBerets/Suppressed/`)**  
  Loadout configurations for suppressed Special Forces roles (SL, RTO, Sharpshooter, Rifleman).
* **Game Over & Briefing (`/GameOverScreen/`, `/Journal/`)**  
  `DXTR_BaseGameOverScreensConfig.conf` and `Journal_Rattler_OpOrder.conf` handling debrief screens and mission briefing operational orders.

---

## 6. UI & Visual Assets (`/UI/` & `/Assets/`)

* **End Screens & HUD (`/UI/layouts/HUD/GameOver/EndScreen/`)**  
  Custom end screen content layouts for Default, Success, Failure, and Incomplete scenario outcomes (`EndScreenContent_Rattler_...`).
* **Menus & Scenario Info (`/UI/layouts/Menus/`, `/UI/layouts/ScenarioInfoHUD/`)**  
  Custom faction welcome screen (`DXTR_WelcomeScreenFaction.layout`), briefing journal (`Journal.layout`), scroll backgrounds, and HUD scenario elements.
* **Images & Textures (`/UI/DXTR_Images/`, `/UI/Textures/EditorPreviews/`)**  
  4K menu background textures (`Background4kLAV25.png`, `Background4kNightPatrolGullBayDock.png`, etc.), custom flag textures (`PatriotsFlag...`), and editor preview thumbnails for all custom Patriot units and groups.
* **Materials (`/Assets/`)**  
  Custom vehicle decal and skin materials (`.emat`) for Mi-8, UH-1H, and LAV-25 exterior variants.

---

## 7. Audio & Localization (`/Sounds/`, `/Language/`)

* **Radio Protocol & Sirens (`/Sounds/`)**  
  Custom radio protocol WAV samples (`CP_MISCELLANEOUSFEEDBACK_RADIOOUT...`, roger beeps), siren audio sound projects (`Structures_Siren.acp`), and UI editor ping sounds.
* **String Tables (`/Language/`)**  
  `DXTR_Rattler_EndScreens.st` containing localized string entries for mission end screens, objectives, and UI prompts.