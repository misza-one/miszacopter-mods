//! The icons for the automatic hover, the brakes and the lights stay off the screen while the pilot looks
//! through the glass of the sight. Its windows tell the first two. Icons of damage still come up.
modded class SCR_BaseVehicleInfo
{
	//------------------------------------------------------------------------------------------------
	protected bool RIS_IsReplaced()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override event void DisplayUpdate(IEntity owner, float timeSlice)
	{
		if (!RIS_IsReplaced() || !RIS_Mi24Display.IsInUse())
		{
			super.DisplayUpdate(owner, timeSlice);
			return;
		}

		// The icon has to be drawn again as soon as it may come back
		m_eState = EVehicleInfoState.NOT_INITIALIZED;
		if (m_wRoot && m_bShown)
			Show(false);
	}
}

modded class SCR_VInfoAutoHover
{
	//------------------------------------------------------------------------------------------------
	override protected bool RIS_IsReplaced()
	{
		return true;
	}
}

modded class SCR_VInfoParkingBrakeHeli
{
	//------------------------------------------------------------------------------------------------
	override protected bool RIS_IsReplaced()
	{
		return true;
	}
}

modded class SCR_VInfoLandingLights
{
	//------------------------------------------------------------------------------------------------
	override protected bool RIS_IsReplaced()
	{
		return true;
	}
}
