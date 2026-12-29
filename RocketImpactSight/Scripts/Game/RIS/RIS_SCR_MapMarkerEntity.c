//! The marks that move with players know themselves who may see them, but the game asks them only while the paper map is
//! open. The map of the screens needs it at any time.
modded class SCR_MapMarkerEntity
{
	//------------------------------------------------------------------------------------------------
	//! \return true when the paper map of this player would show it
	bool RIS_IsShown()
	{
		return IsVisible();
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when it is one of the squad of the player
	bool RIS_IsOwnSquad()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	string RIS_GetText()
	{
		return m_sText;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] images,image picture of the flag of a squad
	//! \return false without one
	bool RIS_GetFlag(out ResourceName images, out string image)
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	vector RIS_GetPlace()
	{
		if (m_Target)
			return m_Target.GetOrigin();

		return m_vPos;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that player is not on another side
	protected static bool RIS_IsFriend(int player)
	{
		Faction own = SCR_FactionManager.SGetLocalPlayerFaction();
		return own && !own.IsFactionEnemy(SCR_FactionManager.SGetPlayerFaction(player));
	}

	//------------------------------------------------------------------------------------------------
	//! \return the squad of that player, null without one
	protected static SCR_AIGroup RIS_GetSquad(int player)
	{
		SCR_GroupsManagerComponent groups = SCR_GroupsManagerComponent.GetInstance();
		if (!groups)
			return null;

		return groups.GetPlayerGroup(player);
	}
}

modded class SCR_MapMarkerSquadLeader
{
	//------------------------------------------------------------------------------------------------
	override bool RIS_IsShown()
	{
		if (m_PlayerID <= 0 || !RIS_IsFriend(m_PlayerID))
			return false;

		UpdateLocalVisibility();
		return super.RIS_IsShown();
	}

	//------------------------------------------------------------------------------------------------
	override bool RIS_IsOwnSquad()
	{
		SCR_AIGroup squad = RIS_GetSquad(m_PlayerID);
		return squad && squad.IsPlayerInGroup(SCR_PlayerController.GetLocalPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	override bool RIS_GetFlag(out ResourceName images, out string image)
	{
		SCR_AIGroup squad = RIS_GetSquad(m_PlayerID);
		if (!squad)
			return false;

		SCR_Faction side = SCR_Faction.Cast(squad.GetFaction());
		if (!side)
			return false;

		images = side.GetGroupFlagImageSet();
		image = squad.GetGroupFlag();
		if (image.IsEmpty())
			image = side.GetFlagName(0);

		return true;
	}

	//------------------------------------------------------------------------------------------------
	override string RIS_GetText()
	{
		SCR_AIGroup squad = RIS_GetSquad(m_PlayerID);
		if (!squad)
			return string.Empty;

		return SCR_GroupHelperUI.GetTranslatedGroupName(squad);
	}
}

modded class SCR_MapMarkerSquadMember
{
	//------------------------------------------------------------------------------------------------
	override bool RIS_IsShown()
	{
		if (m_iPlayerID <= 0 || !RIS_IsFriend(m_iPlayerID))
			return false;

		UpdateLocalVisibility();
		return super.RIS_IsShown();
	}

	//------------------------------------------------------------------------------------------------
	override bool RIS_IsOwnSquad()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override string RIS_GetText()
	{
		return SCR_PlayerNamesFilterCache.GetInstance().GetPlayerDisplayName(m_iPlayerID);
	}
}
