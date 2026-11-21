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

[ComponentEditorProps(category: "DXTR/GameMode", description: "Tracks multi-act campaign completion via JSON and enforces Act prerequisites.")]
class DXTR_CampaignProgressComponentClass : SCR_BaseGameModeComponentClass
{
}

class DXTR_CampaignProgressComponent : SCR_BaseGameModeComponent
{
	[Attribute("Act01", UIWidgets.ComboBox, "Select which Act this Mission Header represents.", "", {
		new ParamEnum("Act01 - Skalisty Island", "Act01"),
		new ParamEnum("Act02 - Udarnik", "Act02"),
		new ParamEnum("Act03 - Ugoldar", "Act03"),
		new ParamEnum("Act04 - Gorshkovo", "Act04"),
		new ParamEnum("Act05 - Mineraly", "Act05"),
		new ParamEnum("Act06 - Airfield Finale", "Act06")
	})]
	protected string m_sCurrentActID;

	[Attribute("$profile:DXTR_KolguyevCampaign.json", UIWidgets.EditBox, "Path to persistent campaign progress JSON file.")]
	protected string m_sSaveFilePath;

	[Attribute("true", UIWidgets.CheckBox, "Automatically record this Act as completed when the scenario ends in victory.")]
	protected bool m_bAutoSaveOnVictory;

	[Attribute("true", UIWidgets.CheckBox, "Reset the entire campaign JSON back to fresh state once Act06 (Airfield) is completed.")]
	protected bool m_bResetCampaignAfterFinale;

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
			Print(string.Format("[DXTR Campaign] WARNING: Prerequisites for '%1' are NOT yet met!", m_sCurrentActID), LogLevel.WARNING);
		}
		else
		{
			Print(string.Format("[DXTR Campaign] Prerequisites verified for '%1'. Act active.", m_sCurrentActID), LogLevel.NORMAL);
		}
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
			case "Act06":
			{
				m_CampaignData.m_bAct06_Airfield = true;
				if (m_bResetCampaignAfterFinale)
				{
					Print("[DXTR Campaign] Finale (Act06) completed! Resetting campaign progression for next cycle.", LogLevel.NORMAL);
					m_CampaignData.ResetAll();
				}
				break;
			}
		}

		SaveCampaignData();
		Print(string.Format("[DXTR Campaign] Progress saved: '%1' marked COMPLETE.", actID), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	bool ArePrerequisitesMet(string actID)
	{
		if (!m_CampaignData)
			LoadCampaignData();

		if (actID == "Act01")
			return true;

		if (actID == "Act02" || actID == "Act03" || actID == "Act04" || actID == "Act05")
			return m_CampaignData.m_bAct01_Skalisty;

		if (actID == "Act06")
		{
			return m_CampaignData.m_bAct01_Skalisty
				&& m_CampaignData.m_bAct02_Udarnik
				&& m_CampaignData.m_bAct03_Ugoldar
				&& m_CampaignData.m_bAct04_Gorshkovo
				&& m_CampaignData.m_bAct05_Mineraly;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	string GetNextEligibleActID()
	{
		if (!m_CampaignData)
			LoadCampaignData();

		if (!m_CampaignData.m_bAct01_Skalisty)
			return "Act01";

		if (!m_CampaignData.m_bAct02_Udarnik)
			return "Act02";

		if (!m_CampaignData.m_bAct03_Ugoldar)
			return "Act03";

		if (!m_CampaignData.m_bAct04_Gorshkovo)
			return "Act04";

		if (!m_CampaignData.m_bAct05_Mineraly)
			return "Act05";

		if (!m_CampaignData.m_bAct06_Airfield)
			return "Act06";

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
		Print("[DXTR Campaign] Campaign progress manually reset.", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected void LoadCampaignData()
	{
		m_CampaignData = new DXTR_KolguyevCampaignSaveData();

		if (FileIO.FileExists(m_sSaveFilePath))
		{
			m_CampaignData.LoadFromFile(m_sSaveFilePath);
		}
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

		Print(string.Format("[DXTR Campaign Status] Act01(Skalisty): %1 | Act02(Udarnik): %2 | Act03(Ugoldar): %3 | Act04(Gorshkovo): %4 | Act05(Mineraly): %5 | Act06(Airfield): %6",
			m_CampaignData.m_bAct01_Skalisty,
			m_CampaignData.m_bAct02_Udarnik,
			m_CampaignData.m_bAct03_Ugoldar,
			m_CampaignData.m_bAct04_Gorshkovo,
			m_CampaignData.m_bAct05_Mineraly,
			m_CampaignData.m_bAct06_Airfield), LogLevel.NORMAL);
	}
}