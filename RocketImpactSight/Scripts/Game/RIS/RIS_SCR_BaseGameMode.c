//! The server tells its guests what its mission has chosen for the missile warner of WCS (RIS_WarningMode). This comes with the first
//! things a guest gets, before any vehicle.
modded class SCR_BaseGameMode
{
	[RplProp(onRplName: "RIS_TakeWarningMode")]
	protected int m_iRIS_WarningMode = RIS_WarningMode.UNKNOWN;

	//------------------------------------------------------------------------------------------------
	protected void RIS_TakeWarningMode()
	{
		RIS_WarningMode.Take(m_iRIS_WarningMode);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		super.EOnInit(owner);
		if (Replication.IsServer())
			m_iRIS_WarningMode = RIS_WarningMode.Get();
	}

	//------------------------------------------------------------------------------------------------
	override void OnGameEnd()
	{
		RIS_WarningMode.Restore();
		super.OnGameEnd();
	}
}
