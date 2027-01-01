//! Brings what a player does with the radar and the targets of the crew to the server.
modded class SCR_PlayerController
{
	//! True while the view through the sight waits for the player, and while its key is held
	protected bool m_bRIS_SightWaits;
	protected bool m_bRIS_FocusDown;

	//------------------------------------------------------------------------------------------------
	void RIS_AskSwitchRadar(notnull SCR_HelicopterControllerComponent helicopter, bool on, int range)
	{
		Rpc(RpcAsk_RIS_SwitchRadar, Replication.FindItemId(helicopter), on, range);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskTakeRadarTarget(notnull SCR_HelicopterControllerComponent helicopter, RIS_ESeat seat, RplId target, RIS_ETargetSource source)
	{
		Rpc(RpcAsk_RIS_TakeRadarTarget, Replication.FindItemId(helicopter), seat, target, source);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskTakePlace(notnull SCR_HelicopterControllerComponent helicopter, RIS_ESeat seat, vector place, RIS_ETargetSource source)
	{
		Rpc(RpcAsk_RIS_TakePlace, Replication.FindItemId(helicopter), seat, place, source);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskTakePoint(notnull SCR_HelicopterControllerComponent helicopter, vector place, int moved)
	{
		Rpc(RpcAsk_RIS_TakePoint, Replication.FindItemId(helicopter), place, moved);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskDropPoint(notnull SCR_HelicopterControllerComponent helicopter)
	{
		Rpc(RpcAsk_RIS_DropPoint, Replication.FindItemId(helicopter));
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskTellHandFlares(notnull SCR_HelicopterControllerComponent helicopter)
	{
		Rpc(RpcAsk_RIS_TellHandFlares, Replication.FindItemId(helicopter));
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskSetMark(notnull SCR_HelicopterControllerComponent helicopter, RplId vehicle, RIS_EMark mark)
	{
		Rpc(RpcAsk_RIS_SetMark, Replication.FindItemId(helicopter), vehicle, mark);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskShare(notnull SCR_HelicopterControllerComponent helicopter, bool shares)
	{
		Rpc(RpcAsk_RIS_Share, Replication.FindItemId(helicopter), shares);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskTellTeam(notnull SCR_HelicopterControllerComponent helicopter, notnull array<RplId> vehicles, notnull array<vector> places, notnull array<float> ages, notnull array<RplId> wrecks)
	{
		Rpc(RpcAsk_RIS_TellTeam, Replication.FindItemId(helicopter), vehicles, places, ages, wrecks);
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskClearTeam(notnull SCR_HelicopterControllerComponent helicopter)
	{
		Rpc(RpcAsk_RIS_ClearTeam, Replication.FindItemId(helicopter));
	}

	//------------------------------------------------------------------------------------------------
	void RIS_AskDropRadarTarget(notnull SCR_HelicopterControllerComponent helicopter, RIS_ESeat seat, RplId target, bool byKey)
	{
		Rpc(RpcAsk_RIS_DropRadarTarget, Replication.FindItemId(helicopter), seat, target, byKey);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_SwitchRadar(RplId helicopter, bool on, int range)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_SwitchRadar(on, RIS_Radar.ClampRange(range));
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_TakeRadarTarget(RplId helicopter, RIS_ESeat seat, RplId target, RIS_ETargetSource source)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller && RIS_Radar.CanBeTarget(RIS_NetworkNumber.Find(target)))
			controller.RIS_TakeRadarTarget(seat, target, source);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_TakePlace(RplId helicopter, RIS_ESeat seat, vector place, RIS_ETargetSource source)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_TakePlace(seat, place, source);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_TakePoint(RplId helicopter, vector place, int moved)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_TakePoint(place, moved);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_DropPoint(RplId helicopter)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_DropPoint();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_TellHandFlares(RplId helicopter)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_TellHandFlares();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_SetMark(RplId helicopter, RplId vehicle, RIS_EMark mark)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller && vehicle.IsValid())
			controller.RIS_SetMark(vehicle, mark);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_Share(RplId helicopter, bool shares)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_Share(shares);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_TellTeam(RplId helicopter, array<RplId> vehicles, array<vector> places, array<float> ages, array<RplId> wrecks)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller && vehicles && places && ages && wrecks)
			controller.RIS_TellTeam(vehicles, places, ages, wrecks, GetPlayerId());
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_ClearTeam(RplId helicopter)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_ClearTeam();
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_RIS_DropRadarTarget(RplId helicopter, RIS_ESeat seat, RplId target, bool byKey)
	{
		SCR_HelicopterControllerComponent controller = RIS_FindHelicopter(helicopter);
		if (controller)
			controller.RIS_DropRadarTarget(seat, target, byKey);
	}

	//------------------------------------------------------------------------------------------------
	//! \return null when this player does not belong to its crew
	protected SCR_HelicopterControllerComponent RIS_FindHelicopter(RplId id)
	{
		SCR_HelicopterControllerComponent controller = SCR_HelicopterControllerComponent.Cast(Replication.FindItem(id));
		if (controller && controller.RIS_IsInCrew(GetControlledEntity()))
			return controller;

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Lets the pilot look elsewhere without ending the view through the sight, which is the focus of the game
	//! \param[in] waits true until they go back to it
	void RIS_HoldSight(bool waits)
	{
		m_bRIS_SightWaits = waits;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while the player looks through the sight because of its key, and that does not wait
	bool RIS_IsAiming()
	{
		return !m_bRIS_SightWaits && (m_bRIS_FocusDown || m_eFocusToggle == SCR_EFocusToggleMode.VEHICLE);
	}

	//------------------------------------------------------------------------------------------------
	override float GetFocusValue(float adsProgress = 0, float dt = -1)
	{
		bool isDown = GetGame().GetInputManager().GetActionTriggered("Focus");
		if (isDown && !m_bRIS_FocusDown)
			m_bRIS_SightWaits = false;

		m_bRIS_FocusDown = isDown;
		float focus = super.GetFocusValue(adsProgress, dt);
		if (m_bRIS_SightWaits)
			return 0;

		return focus;
	}

	//------------------------------------------------------------------------------------------------
	override void ActionFocusToggleVehicle(float value = 0.0, EActionTrigger reason = 0)
	{
		// It is still switched on and only waits, so the key brings it back
		bool isBack = m_bRIS_SightWaits && m_eFocusToggle == SCR_EFocusToggleMode.VEHICLE;
		m_bRIS_SightWaits = false;
		if (!isBack)
			super.ActionFocusToggleVehicle(value, reason);
	}
}
