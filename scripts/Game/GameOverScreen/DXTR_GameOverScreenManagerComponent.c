[ComponentEditorProps(category: "GameScripted/GameOver", description: "Filter game over types to simple Victory, Defeat, Neutral, or Undefined.")]
class DXTR_GameOverScreenManagerComponentClass : SCR_GameOverScreenManagerComponentClass
{
}

class DXTR_GameOverScreenManagerComponent : SCR_GameOverScreenManagerComponent
{
	// Override the type resolution logic to restrict screen outcomes
	override protected EGameOverTypes GetGameOverType(int endReason, int playerId, array<int> winningPlayers, Faction factionPlayer, array<Faction> factionsVictor, bool isFactionVictory)
	{
		// 1. Explicit Undefined / Unhandled
		if (endReason == EGameOverTypes.ENDREASON_UNDEFINED)
		{
			return EGameOverTypes.ENDREASON_UNDEFINED;
		}

		// 2. Faction-based Victory / Defeat evaluation
		if (isFactionVictory)
		{
			if (!factionPlayer)
				return EGameOverTypes.NEUTRAL;
			
			if (factionsVictor.Contains(factionPlayer))
				return EGameOverTypes.EDITOR_FACTION_VICTORY; // Standard Victory Screen
			
			return EGameOverTypes.EDITOR_FACTION_DEFEAT; // Standard Loose / Defeat Screen
		}

		// 3. Individual / Deathmatch-style Victory / Defeat evaluation
		if (winningPlayers.Contains(playerId))
		{
			return EGameOverTypes.DEATHMATCH_VICTORY_SCORE; // Individual Victory
		}
		else if (!winningPlayers.IsEmpty())
		{
			return EGameOverTypes.DEATHMATCH_DEFEAT_SCORE; // Individual Loose / Defeat
		}

		// 4. Default Fallback
		return EGameOverTypes.NEUTRAL;
	}
}