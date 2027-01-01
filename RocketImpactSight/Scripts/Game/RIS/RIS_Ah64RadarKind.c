//! The radar of the AH-64D, after the real AN/APG-78: 90 degrees ahead, up to 8 km, and its antenna is in the dome above the rotor.
//! So the helicopter can hide behind a hill or a house and look over it.
class RIS_Ah64RadarKind : RIS_RadarKind
{
	//! False gives every AH-64D a radar, also without the dome or when that is destroyed. Decided on 2026-12-31: as in the real
	//! one there is none without it.
	protected static const bool NEEDS_DOME = true;
	protected static const string DOME = "AH64D_Radar.";

	//! Milliseconds between two looks for it. For a guest of a server the parts of a helicopter come one after the other.
	protected static const int LOOK_STEP = 1000;

	//! Metres from the origin of the helicopter to the middle of the dome, until it is found
	protected static const vector ABOVE = "0 4.52 0";

	protected static const string SCALES = "2000|4000|8000";
	protected static ref array<int> s_aScales;

	protected static int s_iAh64Range = 4000;

	protected IEntity m_Dome;
	protected int m_iNextLook;
	protected vector m_vAntenna = ABOVE;

	//------------------------------------------------------------------------------------------------
	override array<IEntity> FindParts(notnull IEntity vehicle)
	{
		return RIS_Ah64Screens.FindScreens(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	override bool HasAntenna(notnull IEntity vehicle)
	{
		if (!m_Dome && System.GetTickCount() > m_iNextLook)
			FindDome(vehicle);

		return m_Dome || !NEEDS_DOME;
	}

	//------------------------------------------------------------------------------------------------
	protected void FindDome(notnull IEntity vehicle)
	{
		m_iNextLook = System.GetTickCount() + LOOK_STEP;
		array<IEntity> domes = RIS_Screen.FindParts(vehicle, {DOME});
		if (domes.IsEmpty())
			return;

		m_Dome = domes[0];
		vector low, high;
		m_Dome.GetBounds(low, high);
		m_vAntenna = vehicle.CoordToLocal(m_Dome.CoordToParent((low + high) * 0.5));
	}

	//------------------------------------------------------------------------------------------------
	override float GetSector()
	{
		return 45;
	}

	//------------------------------------------------------------------------------------------------
	override float GetSweepTime()
	{
		return 1.5;
	}

	//------------------------------------------------------------------------------------------------
	override vector GetAntenna()
	{
		return m_vAntenna;
	}

	//------------------------------------------------------------------------------------------------
	override vector GetCameraWindow(notnull IEntity vehicle)
	{
		return RIS_TadsCamera.GetPlaceOf(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsInCameraReach(notnull IEntity vehicle, vector position)
	{
		return RIS_TadsCamera.IsInSight(vehicle, RIS_TadsCamera.GetPlaceOf(vehicle), position);
	}

	//------------------------------------------------------------------------------------------------
	override bool IsCameraShared()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override RIS_GunnerSight CreateGunnerSight()
	{
		return new RIS_TadsSight();
	}

	//------------------------------------------------------------------------------------------------
	//! There is nothing between the scales
	override int GetRange(int wanted)
	{
		int nearest = GetRanges()[0];
		foreach (int scale : GetRanges())
		{
			if (Math.AbsInt(scale - wanted) < Math.AbsInt(nearest - wanted))
				nearest = scale;
		}

		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	override array<int> GetRanges()
	{
		if (!s_aScales)
			s_aScales = RIS_Table.SplitInts(SCALES);

		return s_aScales;
	}

	//------------------------------------------------------------------------------------------------
	override int GetLastRange()
	{
		return s_iAh64Range;
	}

	//------------------------------------------------------------------------------------------------
	override void KeepRange(int range)
	{
		s_iAh64Range = range;
	}
}
