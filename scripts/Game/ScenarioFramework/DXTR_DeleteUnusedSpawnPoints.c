class DXTR_DeleteUnusedLZLayers
{
	static void DisableUnusedLZsForPlayer(IEntity player)
	{
		if (!player)
		{
			Print("[DXTR Cleanup] Error: Null player entity passed to DisableUnusedLZsForPlayer.", LogLevel.WARNING);
			return;
		}

		// Allow spatial transform to settle after initial deployment
		GetGame().GetCallqueue().CallLater(ExecuteLZCleanup, 1500, false, player);
	}

	static void ExecuteLZCleanup(IEntity player)
	{
		if (!player)
		{
			Print("[DXTR Cleanup] Error: Player entity lost before ExecuteLZCleanup ran.", LogLevel.WARNING);
			return;
		}

		BaseWorld world = GetGame().GetWorld();
		if (!world)
		{
			Print("[DXTR Cleanup] Error: Invalid BaseWorld reference.", LogLevel.ERROR);
			return;
		}

		array<string> lzParentNames = {
			"ABLZ_2", "AFLZ_1", "AHLZ_1", "AHLZ_2", "AHLZ_3", "BRLZ_2", "BRLZ_3", "GBLZ_1", "HBLZ_1", "HBLZ_2", "SBLZ_2", "SBLZ_3", "WPLZ_1", "WPLZ_2"
		};

		vector playerPos = player.GetOrigin();
		string chosenLZName = "";
		float minDistanceSq = 99999999.0;

		Print(string.Format("[DXTR Cleanup] Starting LZ check for player at world pos: %1", playerPos));

		// 1. Identify which LZ the player selected using absolute world transformations
		foreach (string lzName : lzParentNames)
		{
			IEntity lzEntity = world.FindEntityByName(lzName);
			if (!lzEntity)
			{
				Print(string.Format("[DXTR Cleanup] Warning: LZ entity '%1' not found in world hierarchy.", lzName), LogLevel.WARNING);
				continue;
			}

			vector lzPos = lzEntity.GetOrigin();
			
			// If parent layer entity sits at origin <0,0,0>, query absolute world transform matrix of child zero
			if (lzPos == vector.Zero && lzEntity.GetChildren())
			{
				vector childTransform[4];
				lzEntity.GetChildren().GetWorldTransform(childTransform);
				lzPos = childTransform[3]; // Index 3 holds the world space translation vector
			}

			float distSq = vector.DistanceSq(playerPos, lzPos);
			Print(string.Format("[DXTR Cleanup] Evaluated LZ '%1' at Pos: %2 | DistanceSq: %3", lzName, lzPos, distSq));

			if (distSq < minDistanceSq)
			{
				minDistanceSq = distSq;
				chosenLZName = lzName;
			}
		}

		Print(string.Format("[DXTR Cleanup] Closest LZ matched: '%1' with DistanceSq: %2 (Threshold: 90000.0)", chosenLZName, minDistanceSq));

		// 2. Process deactivation if chosen LZ was matched (within 300m threshold / 90000 sq dist)
		if (chosenLZName != "" && minDistanceSq < 90000.0) 
		{
			Print(string.Format("[DXTR Cleanup] Successfully matched LZ '%1'. Spawning permanent US spawn point...", chosenLZName));

			// A. Create standalone US spawn point at chosen position for future respawns
			EntitySpawnParams params = new EntitySpawnParams();
			params.Transform[3] = playerPos;

			Resource resource = Resource.Load("{5A2220DD0C16958B}Prefabs/MP/Spawning/SpawnPoint_US.et");
			if (resource.IsValid())
			{
				IEntity newSpawnEnt = GetGame().SpawnEntityPrefab(resource, world, params);
				if (newSpawnEnt)
				{
					SCR_SpawnPoint spawnPoint = SCR_SpawnPoint.Cast(newSpawnEnt.FindComponent(SCR_SpawnPoint));
					if (spawnPoint)
					{
						spawnPoint.SetFactionKey("US");
						Print("[DXTR Cleanup] Permanent US Spawn Point successfully initialized.");
					}
				}
			}
			else
			{
				Print("[DXTR Cleanup] Error: Failed to load US Spawn Point prefab resource.", LogLevel.ERROR);
			}

			// B. Deactivate triggers & unregister spawn points for the 13 UNUSED LZs
			int deactivatedCount = 0;
			foreach (string lzName : lzParentNames)
			{
				if (lzName == chosenLZName)
					continue;

				IEntity lzEntity = world.FindEntityByName(lzName);
				if (!lzEntity)
					continue;

				DeactivateLZHierarchy(lzEntity);
				deactivatedCount++;
			}
			
			Print(string.Format("[DXTR Cleanup] Deactivated %1 unused LZ parent layers.", deactivatedCount));
		}
		else
		{
			Print(string.Format("[DXTR Cleanup] ERROR: No valid LZ found within 300m of player pos %1! Skipping cleanup.", playerPos), LogLevel.WARNING);
		}
	}

	static void DeactivateLZHierarchy(IEntity parent)
	{
		if (!parent)
			return;

		// 1. Unregister spawn point cleanly from the game mode manager
		SCR_SpawnPoint spawnPoint = SCR_SpawnPoint.Cast(parent.FindComponent(SCR_SpawnPoint));
		if (spawnPoint)
		{
			spawnPoint.SetFactionKey("");
		}

		// 2. Hard delete the parent entity (Enfusion automatically cascades deletion to all children/triggers)
		delete parent;
	}
}