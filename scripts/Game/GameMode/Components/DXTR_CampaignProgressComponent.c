[ComponentEditorProps(category: "DXTR/GameMode", description: "In-session Dynamic Operations & Escalation Director. Chains Skalisty Island into dynamic mainland objectives, tracks stage flare counts, gates escalation on comms survival, and unlocks forward LZ spawn points.")]
class DXTR_CampaignProgressComponentClass : SCR_BaseGameModeComponentClass
{
}

class DXTR_CampaignProgressComponent : SCR_BaseGameModeComponent
{
	[Attribute("Act01", UIWidgets.ComboBox, "Initial Stage Area activated when the operation begins.", "", {
		new ParamEnum("Act01 - Skalisty Island (FOB)", "Act01"),
		new ParamEnum("Act02 - Udarnik", "Act02"),
		new ParamEnum("Act03 - Ugoldar", "Act03"),
		new ParamEnum("Act04 - Gorshkovo", "Act04"),
		new ParamEnum("Act05 - Mineraly", "Act05"),
		new ParamEnum("Act06 - Airfield Diversion", "Act06")
	})]
	protected string m_sInitialStageID;

	[Attribute("Act02,Act03,Act04,Act05", UIWidgets.EditBox, "Comma-separated pool of mainland Stage IDs eligible for random Stage 2 selection.")]
	protected string m_sMainlandStagePool;

	[Attribute("0", UIWidgets.Slider, "Starting Soviet Alert Level for mainland stages (0 = a0 Base, 4 = a4 Max Escalation).", "0 4 1")]
	protected int m_iBaseAlertLevel;

	[Attribute("3", UIWidgets.Slider, "Number of flare launches within a stage required to escalate Soviet Alert Level by +1.", "1 10 1")]
	protected int m_iFlaresPerEscalation;

	[Attribute("-1", UIWidgets.EditBox, "Force Threat Tier override for solo testing (-1 = Dynamic, 0-4 = Forced Tier)")]
	protected int m_iDebugForceThreatTier;

	protected string m_sActiveStageID;
	protected int m_iCurrentAlertLevel;
	protected int m_iStageFlareCount = 0;
	protected bool m_bCommsDestroyed = false;
	protected bool m_bFlareEscalationTriggered = false;
	protected ref array<string> m_aCompletedStages = {};
	
	//------------------------------------------------------------------------------------------------
	override void OnGameModeStart()
	{
		super.OnGameModeStart();

		if (!Replication.IsServer())
			return;

		// Subscribe to Core's flare event without coupling Core to Rattler
		DXTR_SentryFlareLogicComponent.GetOnFlareLaunched().Insert(OnSentryFlareLaunched);

		m_iCurrentAlertLevel = Math.ClampInt(m_iBaseAlertLevel, 0, 4);
		m_sActiveStageID = NormalizeStageID(m_sInitialStageID);

		Print(string.Format("[DXTR_OpsDirector] Starting operation at Stage '%1' (Alert Level: %2).", m_sActiveStageID, m_iCurrentAlertLevel), LogLevel.NORMAL);

		GetGame().GetCallqueue().CallLater(FilterSpawnPointsForStage, 500, false, m_sActiveStageID);
		ActivateStage(m_sActiveStageID);
	}

	//------------------------------------------------------------------------------------------------
	void ~DXTR_CampaignProgressComponent()
	{
		DXTR_SentryFlareLogicComponent.GetOnFlareLaunched().Remove(OnSentryFlareLaunched);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnSentryFlareLaunched(int count)
	{
		RegisterFlareLaunch(count);
	}
	
	//------------------------------------------------------------------------------------------------
	//! Activates a specific stage Area, resets stage flare/comms state, and updates spawn points to match
	void ActivateStage(string stageID)
	{
		if (!Replication.IsServer())
			return;

		stageID = NormalizeStageID(stageID);

		string targetAreaName = GetAreaNameForStage(stageID);
		if (targetAreaName.IsEmpty())
		{
			Print(string.Format("[DXTR_OpsDirector] Unknown Stage ID '%1'.", stageID), LogLevel.WARNING);
			return;
		}

		m_sActiveStageID = stageID;
		m_iStageFlareCount = 0;
		m_bCommsDestroyed = false;
		m_bFlareEscalationTriggered = false;
		
		int tier = ResolveThreatTierForStage(stageID);

		FilterSpawnPointsForStage(stageID);
		ApplyThreatLayersToArea(targetAreaName, tier);
	}

	//------------------------------------------------------------------------------------------------
	//! Marks current stage complete and activates a specific next stage (e.g., "Act04")
	void AdvanceToStage(string nextStageID)
	{
		if (!Replication.IsServer())
			return;

		if (!m_sActiveStageID.IsEmpty() && !m_aCompletedStages.Contains(m_sActiveStageID))
			m_aCompletedStages.Insert(m_sActiveStageID);

		Print(string.Format("[DXTR_OpsDirector] Stage '%1' complete -> Advancing to '%2' (Alert Level: %3).", m_sActiveStageID, nextStageID, m_iCurrentAlertLevel), LogLevel.NORMAL);
		ActivateStage(nextStageID);
	}

	//------------------------------------------------------------------------------------------------
	//! Picks an uncompleted mainland stage from m_sMainlandStagePool at random and activates it
	void AdvanceToRandomMainlandStage()
	{
		if (!Replication.IsServer())
			return;

		if (!m_sActiveStageID.IsEmpty() && !m_aCompletedStages.Contains(m_sActiveStageID))
			m_aCompletedStages.Insert(m_sActiveStageID);

		array<string> rawPool = {};
		m_sMainlandStagePool.Split(",", rawPool, true);

		array<string> candidates = {};
		foreach (string id : rawPool)
		{
			string cleanID = NormalizeStageID(id);
			if (!cleanID.IsEmpty() && !m_aCompletedStages.Contains(cleanID))
				candidates.Insert(cleanID);
		}

		if (candidates.IsEmpty())
		{
			Print("[DXTR_OpsDirector] No uncompleted mainland stages left in pool!", LogLevel.WARNING);
			return;
		}

		string chosenStage = candidates.GetRandomElement();
		Print(string.Format("[DXTR_OpsDirector] Randomly selected mainland target: '%1' (Alert Level: %2).", chosenStage, m_iCurrentAlertLevel), LogLevel.NORMAL);
		ActivateStage(chosenStage);
	}

	//------------------------------------------------------------------------------------------------
	//! Marks the active sector's comms/command vehicle as destroyed, preventing future flares from escalating alert
	void SetCommsDestroyed(bool destroyed = true)
	{
		if (!Replication.IsServer())
			return;

		m_bCommsDestroyed = destroyed;
		Print(string.Format("[DXTR_OpsDirector] Sector '%1' comms destroyed = %2 (Current Alert Level: %3).", m_sActiveStageID, m_bCommsDestroyed, m_iCurrentAlertLevel), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	bool IsCommsDestroyed()
	{
		return m_bCommsDestroyed;
	}

//------------------------------------------------------------------------------------------------
	//! Called by DXTR_SentryFlareLogicComponent whenever a flare is launched (escalates at most once per stage)
	void RegisterFlareLaunch(int count = 1)
	{
		if (!Replication.IsServer())
			return;

		if (m_bFlareEscalationTriggered)
		{
			Print(string.Format("[DXTR_OpsDirector] Flare launch ignored for escalation in '%1' — flare escalation already applied this stage.", m_sActiveStageID), LogLevel.NORMAL);
			return;
		}

		if (m_bCommsDestroyed)
		{
			Print(string.Format("[DXTR_OpsDirector] Flare launch ignored for escalation in '%1' — sector comms already destroyed!", m_sActiveStageID), LogLevel.NORMAL);
			return;
		}

		m_iStageFlareCount += count;
		int threshold = Math.Max(1, m_iFlaresPerEscalation);

		Print(string.Format("[DXTR_OpsDirector] Flare launch recorded (%1/%2 toward alert escalation in '%3').", m_iStageFlareCount, threshold, m_sActiveStageID), LogLevel.NORMAL);

		if (m_iStageFlareCount >= threshold)
		{
			m_bFlareEscalationTriggered = true;
			EscalateAlertLevel(1);
		}
	}
	
	//------------------------------------------------------------------------------------------------
	int GetStageFlareCount()
	{
		return m_iStageFlareCount;
	}

	//------------------------------------------------------------------------------------------------
	//! Increases live Soviet Alert Level (0-4) when flares, alarms, or QRF trigger
	void EscalateAlertLevel(int delta = 1)
	{
		if (!Replication.IsServer())
			return;

		int oldLevel = m_iCurrentAlertLevel;
		m_iCurrentAlertLevel = Math.ClampInt(m_iCurrentAlertLevel + delta, 0, 4);
		Print(string.Format("[DXTR_OpsDirector] Soviet Alert Level escalated: %1 -> %2.", oldLevel, m_iCurrentAlertLevel), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Reduces live Soviet Alert Level (0-4), e.g. after completing the Airfield Diversion
	void ReduceAlertLevel(int delta = 1)
	{
		if (!Replication.IsServer())
			return;

		int oldLevel = m_iCurrentAlertLevel;
		m_iCurrentAlertLevel = Math.ClampInt(m_iCurrentAlertLevel - delta, 0, 4);
		Print(string.Format("[DXTR_OpsDirector] Soviet Alert Level reduced: %1 -> %2.", oldLevel, m_iCurrentAlertLevel), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	int GetCurrentAlertLevel()
	{
		return m_iCurrentAlertLevel;
	}

	//------------------------------------------------------------------------------------------------
	string GetActiveStageID()
	{
		return m_sActiveStageID;
	}

	//------------------------------------------------------------------------------------------------
	protected int ResolveThreatTierForStage(string stageID)
	{
		if (m_iDebugForceThreatTier >= 0)
			return Math.ClampInt(m_iDebugForceThreatTier, 0, 4);

		// Stage 1 (Skalisty Island): Scale a0_-a4_ by connected player count
		if (stageID == "Act01")
		{
			int playerCount = 1;
			PlayerManager pm = GetGame().GetPlayerManager();
			if (pm)
				playerCount = pm.GetPlayerCount();

			if (playerCount <= 2) return 0;
			if (playerCount <= 4) return 1;
			if (playerCount <= 6) return 2;
			if (playerCount <= 8) return 3;
			return 4;
		}

		// Mainland Stages: Use live in-session Soviet Alert Level
		return m_iCurrentAlertLevel;
	}

	//------------------------------------------------------------------------------------------------
	//! Enables DXTR_SpawnPoint_<stageID>_* for the active stage and disables all other Act spawn points
	void FilterSpawnPointsForStage(string stageID)
	{
		if (!Replication.IsServer())
			return;

		stageID = NormalizeStageID(stageID);

		array<SCR_SpawnPoint> spawnPoints = SCR_SpawnPoint.GetSpawnPoints();
		if (!spawnPoints)
			return;

		string activePrefix = "DXTR_SpawnPoint_" + stageID + "_";
		int enabledCount = 0;
		int disabledCount = 0;

		foreach (SCR_SpawnPoint sp : spawnPoints)
		{
			if (!sp)
				continue;

			string spName = sp.GetName();
			if (!spName.StartsWith("DXTR_SpawnPoint_Act"))
				continue;

			if (spName.StartsWith(activePrefix))
			{
				sp.SetFactionKey("US");
				enabledCount++;
			}
			else
			{
				sp.SetFactionKey("");
				disabledCount++;
			}
		}

		Print(string.Format("[DXTR_OpsDirector] Spawn points updated for '%1' (%2 active, %3 disabled).", stageID, enabledCount, disabledCount), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void ApplyThreatLayersToArea(string areaName, int maxTier)
	{
		IEntity areaEnt = GetGame().GetWorld().FindEntityByName(areaName);
		if (!areaEnt)
		{
			Print(string.Format("[DXTR_OpsDirector] Target Area '%1' not found in world.", areaName), LogLevel.WARNING);
			return;
		}

		int activatedCount = 0;
		IEntity child = areaEnt.GetChildren();
		while (child)
		{
			string childName = child.GetName();
			int layerTier = GetPrefixTier(childName);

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

		Print(string.Format("[DXTR_OpsDirector] Area '%1' initialized at Threat Tier %2 (%3 layers active).", areaName, maxTier, activatedCount), LogLevel.NORMAL);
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
	protected string GetAreaNameForStage(string stageID)
	{
		switch (stageID)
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
	protected string NormalizeStageID(string rawID)
	{
		string clean = rawID.Trim();
		int dashIdx = clean.IndexOf(" - ");
		if (dashIdx > 0)
			clean = clean.Substring(0, dashIdx).Trim();

		return clean;
	}
}

//------------------------------------------------------------------------------------------------
//! Scenario Framework Action: Advances the operation to a specific Stage ID or picks a random mainland target
[BaseContainerProps(), SCR_ContainerActionTitle()]
class DXTR_ActionAdvanceStage : SCR_ScenarioFrameworkActionBase
{
	[Attribute("true", UIWidgets.CheckBox, "Pick an uncompleted mainland stage at random from m_sMainlandStagePool.")]
	protected bool m_bPickRandomMainlandStage;

	[Attribute("Act04", UIWidgets.EditBox, "Specific Stage ID to activate if Random is unchecked (e.g., Act02, Act03, Act04, Act05, Act06).")]
	protected string m_sTargetStageID;

	override void OnActivate(IEntity object)
	{
		if (!Replication.IsServer())
			return;

		BaseGameMode gm = GetGame().GetGameMode();
		if (!gm)
			return;

		DXTR_CampaignProgressComponent director = DXTR_CampaignProgressComponent.Cast(gm.FindComponent(DXTR_CampaignProgressComponent));
		if (!director)
			return;

		if (m_bPickRandomMainlandStage)
			director.AdvanceToRandomMainlandStage();
		else
			director.AdvanceToStage(m_sTargetStageID);
	}
}

//------------------------------------------------------------------------------------------------
//! Scenario Framework Action: Adjusts live Soviet Alert Level (+1 escalate, -1 reduce)
[BaseContainerProps(), SCR_ContainerActionTitle()]
class DXTR_ActionModifyAlertLevel : SCR_ScenarioFrameworkActionBase
{
	[Attribute("1", UIWidgets.EditBox, "Alert level delta (+1 to escalate, -1 to reduce).")]
	protected int m_iAlertDelta;

	override void OnActivate(IEntity object)
	{
		if (!Replication.IsServer())
			return;

		BaseGameMode gm = GetGame().GetGameMode();
		if (!gm)
			return;

		DXTR_CampaignProgressComponent director = DXTR_CampaignProgressComponent.Cast(gm.FindComponent(DXTR_CampaignProgressComponent));
		if (!director)
			return;

		if (m_iAlertDelta >= 0)
			director.EscalateAlertLevel(m_iAlertDelta);
		else
			director.ReduceAlertLevel(Math.AbsInt(m_iAlertDelta));
	}
}

//------------------------------------------------------------------------------------------------
//! Scenario Framework Action: Marks the current stage's comms/command truck as destroyed
[BaseContainerProps(), SCR_ContainerActionTitle()]
class DXTR_ActionSetCommsDestroyed : SCR_ScenarioFrameworkActionBase
{
	[Attribute("true", UIWidgets.CheckBox, "Set to true when the sector command truck / comms asset is destroyed.")]
	protected bool m_bCommsDestroyed;

	override void OnActivate(IEntity object)
	{
		if (!Replication.IsServer())
			return;

		BaseGameMode gm = GetGame().GetGameMode();
		if (!gm)
			return;

		DXTR_CampaignProgressComponent director = DXTR_CampaignProgressComponent.Cast(gm.FindComponent(DXTR_CampaignProgressComponent));
		if (director)
			director.SetCommsDestroyed(m_bCommsDestroyed);
	}
}