class DXTR_KolguyevCampaignSaveData : JsonApiStruct
{
	bool m_bAct01_Skalisty;
	bool m_bAct02_Udarnik;
	bool m_bAct03_Ugoldar;
	bool m_bAct04_Gorshkovo;
	bool m_bAct05_Mineraly;
	bool m_bAct06_Airfield;

	void DXTR_KolguyevCampaignSaveData()
	{
		RegV("m_bAct01_Skalisty");
		RegV("m_bAct02_Udarnik");
		RegV("m_bAct03_Ugoldar");
		RegV("m_bAct04_Gorshkovo");
		RegV("m_bAct05_Mineraly");
		RegV("m_bAct06_Airfield");
	}

	void ResetAll()
	{
		m_bAct01_Skalisty = false;
		m_bAct02_Udarnik = false;
		m_bAct03_Ugoldar = false;
		m_bAct04_Gorshkovo = false;
		m_bAct05_Mineraly = false;
		m_bAct06_Airfield = false;
	}
}

[ComponentEditorProps(category: "DXTR/GameMode", description: "Tracks multi-act campaign completion via JSON, enforces Act prerequisites, and activates additive a0_-a4_ threat layers.")]
class DXTR_CampaignProgressComponentClass : SCR_BaseGameModeComponentClass
{
}

class DXTR_CampaignProgressComponent : SCR_BaseGameModeComponent
{
	[Attribute("Act01", UIWidgets.ComboBox, "Select which Act this Mission Header represents.", "", {
		new ParamEnum("Act01 - Skalisty Island (FOB)", "Act01"),
		new ParamEnum("Act02 - Udarnik", "Act02"),
		new ParamEnum("Act03 - Ugoldar", "Act03"),
		new ParamEnum("Act04 - Gorshkovo", "Act04"),
		new ParamEnum("Act05 - Mineraly", "Act05"),
		new ParamEnum("Act06 - Airfield Diversion", "Act06")
	})]
	protected string m_sCurrentActID;

	[Attribute("$profile:DXTR_KolguyevCampaign.json", UIWidgets.EditBox, "Path to persistent campaign progress JSON file.")]
	protected string m_sSaveFilePath;

	[Attribute("true", UIWidgets.CheckBox, "Automatically record this Act as completed when the scenario ends in victory.")]
	protected bool m_bAutoSaveOnVictory;

	[Attribute("false", UIWidgets.CheckBox, "Reset the entire campaign JSON back to fresh state once all main Acts are completed.")]
	protected bool m_bResetCampaignAfterFinale;

	[Attribute("-1", UIWidgets.EditBox, "Force Threat Tier for solo testing (-1 = Auto, 0 = a0 Base, 1 = +a1 Green, 2 = +a2 Yellow, 3 = +a3 Orange, 4 = +a4 Red)")]
	protected int m_iDebugForceThreatTier;

	protected ref DXTR_KolguyevCampaignSaveData m_CampaignData;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!Replication.IsServer())
			return;

		LoadCampaignData();
	}

	override void OnGameModeStart()
	{
		super.OnGameModeStart();

		if (!Replication.IsServer())
			return;

		LoadCampaignData();
		LogCampaignStatus();

		if (!ArePrerequisitesMet(m_sCurrentActID))
		{
			Print(string.Format("[DXTR_Campaign] WARNING: Prerequisites for '%1' are NOT yet met!", m_sCurrentActID), LogLevel.WARNING);
		}
		else
		{
			Print(string.Format("[DXTR_Campaign] Prerequisites verified for '%1'. Act active.", m_sCurrentActID), LogLevel.NORMAL);
		}

		// Filter global spawn points so only DXTR_SpawnPoint_<CurrentActID>_* remain active on the deploy map
		GetGame().GetCallqueue().CallLater(FilterSpawnPointsForCurrentAct, 500, false);

		ConfigureActiveActAndThreatLayers();
	}

	override void OnGameModeEnd(SCR_GameModeEndData data)
	{
		super.OnGameModeEnd(data);

		if (!Replication.IsServer() || !m_bAutoSaveOnVictory)
			return;

		if (data && data.GetEndReason() == EGameOverTypes.EDITOR_FACTION_VICTORY)
		{
			MarkActCompleted(m_sCurrentActID);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Disables any DXTR_SpawnPoint_Act* entities that do not belong to m_sCurrentActID
	protected void FilterSpawnPointsForCurrentAct()
	{
		if (!Replication.IsServer())
			return;

		array<SCR_SpawnPoint> spawnPoints = SCR_SpawnPoint.GetSpawnPoints();
		if (!spawnPoints)
			return;

		string activePrefix = "DXTR_SpawnPoint_" + m_sCurrentActID + "_";
		int disabledCount = 0;

		foreach (SCR_SpawnPoint sp : spawnPoints)
		{
			if (!sp)
				continue;

			string spName = sp.GetName();
			if (!spName.StartsWith("DXTR_SpawnPoint_Act"))
				continue;

			if (!spName.StartsWith(activePrefix))
			{
				sp.SetFactionKey("");
				disabledCount++;
			}
		}

		Print(string.Format("[DXTR_Campaign] Spawn filter active for '%1' (disabled %2 inactive Act spawn points).", m_sCurrentActID, disabledCount), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Determines active target Area and Threat Tier (0-4), then activates matching a0_-a4_ layers
	void ConfigureActiveActAndThreatLayers()
	{
		if (!Replication.IsServer())
			return;

		string targetAreaName = GetAreaNameForAct(m_sCurrentActID);
		if (targetAreaName.IsEmpty())
			return;

		int tier = m_iDebugForceThreatTier;

		if (tier < 0)
		{
			if (m_sCurrentActID == "Act01")
			{
				// Act 01 (Skalisty Island): Scale a0_-a4_ by connected player count
				int playerCount = 1;
				PlayerManager pm = GetGame().GetPlayerManager();
				if (pm)
					playerCount = pm.GetPlayerCount();

				if (playerCount <= 2)
					tier = 0; // a0_ Base
				else if (playerCount <= 4)
					tier = 1; // + a1_ Green
				else if (playerCount <= 6)
					tier = 2; // + a2_ Yellow
				else if (playerCount <= 8)
					tier = 3; // + a3_ Orange
				else
					tier = 4; // + a4_ Red
			}
			else
			{
				// Acts 02-06 (Mainland): Scale a0_-a4_ by Soviet Alert Level (mines completed minus Airfield diversion)
				tier = GetSovietAlertLevel(m_CampaignData.m_bAct06_Airfield);
			}
		}

		ApplyThreatLayersToArea(targetAreaName, tier);
	}

	//------------------------------------------------------------------------------------------------
	//! Iterates direct child layers of areaName and initializes any layer prefixed with a0_..a<maxTier>_
	void ApplyThreatLayersToArea(string areaName, int maxTier)
	{
		IEntity areaEnt = GetGame().GetWorld().FindEntityByName(areaName);
		if (!areaEnt)
		{
			Print(string.Format("[DXTR_Campaign] Target Area '%1' not found in world.", areaName), LogLevel.WARNING);
			return;
		}

		int activatedCount = 0;
		IEntity child = areaEnt.GetChildren();
		while (child)
		{
			string childName = child.GetName();
			int layerTier = GetPrefixTier(childName);

			// Activate if layer has no tier prefix (always-on) or if its tier <= maxTier
			if (layerTier == -1 || layerTier <= maxTier)
			{
				SCR_ScenarioFrameworkLayerBase sfLayer = SCR_ScenarioFrameworkLayerBase.Cast(child.FindComponent(SCR_ScenarioFrameworkLayerBase));
				if (sfLayer)
				{
					sfLayer.Init(null, SCR_ScenarioFrameworkEActivationType.ON_TRIGGER_ACTIVATION);
					activatedCount++;
				}
			}

			child = child.GetSibling();
		}

		Print(string.Format("[DXTR_Campaign] Area '%1' initialized at Threat Tier %2 (%3 layers active).", areaName, maxTier, activatedCount), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected int GetPrefixTier(string layerName)
	{
		if (layerName.StartsWith("a0_")) return 0;
		if (layerName.StartsWith("a1_")) return 1;
		if (layerName.StartsWith("a2_")) return 2;
		if (layerName.StartsWith("a3_")) return 3;
		if (layerName.StartsWith("a4_")) return 4;
		return -1;
	}

	//------------------------------------------------------------------------------------------------
	protected string GetAreaNameForAct(string actID)
	{
		switch (actID)
		{
			case "Act01": return "a1700_SkalistyIsland";
			case "Act02": return "a0300_Udarnik";
			case "Act03": return "a0400_Ugoldar";
			case "Act04": return "a0500_Gorshkovo";
			case "Act05": return "a1100_Mineraly";
			case "Act06": return "a0100_Airfield";
		}
		return string.Empty;
	}

	//------------------------------------------------------------------------------------------------
	void MarkActCompleted(string actID)
	{
		if (!Replication.IsServer())
			return;

		if (!m_CampaignData)
			LoadCampaignData();

		switch (actID)
		{
			case "Act01": m_CampaignData.m_bAct01_Skalisty = true; break;
			case "Act02": m_CampaignData.m_bAct02_Udarnik = true; break;
			case "Act03": m_CampaignData.m_bAct03_Ugoldar = true; break;
			case "Act04": m_CampaignData.m_bAct04_Gorshkovo = true; break;
			case "Act05": m_CampaignData.m_bAct05_Mineraly = true; break;
			case "Act06": m_CampaignData.m_bAct06_Airfield = true; break;
		}

		if (m_bResetCampaignAfterFinale && m_CampaignData.m_bAct01_Skalisty
			&& m_CampaignData.m_bAct02_Udarnik && m_CampaignData.m_bAct03_Ugoldar
			&& m_CampaignData.m_bAct04_Gorshkovo && m_CampaignData.m_bAct05_Mineraly)
		{
			Print("[DXTR_Campaign] All main objectives completed! Resetting campaign progression for next cycle.", LogLevel.NORMAL);
			m_CampaignData.ResetAll();
		}

		SaveCampaignData();
		Print(string.Format("[DXTR_Campaign] Progress saved: '%1' marked COMPLETE.", actID), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	int GetCompletedMainlandActsCount()
	{
		if (!m_CampaignData)
			LoadCampaignData();

		int count = 0;
		if (m_CampaignData.m_bAct02_Udarnik) count++;
		if (m_CampaignData.m_bAct03_Ugoldar) count++;
		if (m_CampaignData.m_bAct04_Gorshkovo) count++;
		if (m_CampaignData.m_bAct05_Mineraly) count++;

		return count;
	}

	//------------------------------------------------------------------------------------------------
	int GetSovietAlertLevel(bool decoyCompleted = false)
	{
		int alertLevel = GetCompletedMainlandActsCount();
		if (decoyCompleted && alertLevel > 0)
			alertLevel--;

		return alertLevel;
	}

	//------------------------------------------------------------------------------------------------
	bool ArePrerequisitesMet(string actID)
	{
		if (!m_CampaignData)
			LoadCampaignData();

		if (actID == "Act01")
			return true;

		if (actID == "Act02" || actID == "Act03" || actID == "Act04" || actID == "Act05" || actID == "Act06")
			return m_CampaignData.m_bAct01_Skalisty;

		return false;
	}

	//------------------------------------------------------------------------------------------------
	string GetNextEligibleActID()
	{
		if (!m_CampaignData)
			LoadCampaignData();

		if (!m_CampaignData.m_bAct01_Skalisty) return "Act01";
		if (!m_CampaignData.m_bAct02_Udarnik) return "Act02";
		if (!m_CampaignData.m_bAct03_Ugoldar) return "Act03";
		if (!m_CampaignData.m_bAct04_Gorshkovo) return "Act04";
		if (!m_CampaignData.m_bAct05_Mineraly) return "Act05";
		if (!m_CampaignData.m_bAct06_Airfield) return "Act06";

		return "Act01";
	}

	//------------------------------------------------------------------------------------------------
	void ResetCampaignProgress()
	{
		if (!Replication.IsServer())
			return;

		if (!m_CampaignData)
			m_CampaignData = new DXTR_KolguyevCampaignSaveData();

		m_CampaignData.ResetAll();
		SaveCampaignData();
		Print("[DXTR_Campaign] Campaign progress manually reset.", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void LoadCampaignData()
	{
		m_CampaignData = new DXTR_KolguyevCampaignSaveData();

		if (FileIO.FileExists(m_sSaveFilePath))
			m_CampaignData.LoadFromFile(m_sSaveFilePath);
		else
		{
			m_CampaignData.ResetAll();
			SaveCampaignData();
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void SaveCampaignData()
	{
		if (!m_CampaignData)
			return;

		m_CampaignData.SaveToFile(m_sSaveFilePath);
	}

	//------------------------------------------------------------------------------------------------
	protected void LogCampaignStatus()
	{
		if (!m_CampaignData)
			return;

		Print(string.Format("[DXTR_Campaign_Status] Act01(Skalisty): %1 | Act02(Udarnik): %2 | Act03(Ugoldar): %3 | Act04(Gorshkovo): %4 | Act05(Mineraly): %5 | Act06(AirfieldDiversion): %6",
			m_CampaignData.m_bAct01_Skalisty,
			m_CampaignData.m_bAct02_Udarnik,
			m_CampaignData.m_bAct03_Ugoldar,
			m_CampaignData.m_bAct04_Gorshkovo,
			m_CampaignData.m_bAct05_Mineraly,
			m_CampaignData.m_bAct06_Airfield), LogLevel.NORMAL);
	}
}