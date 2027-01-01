//! What is different between the radars of two helicopters. This one is in the nose of the Ka-52.
class RIS_RadarKind : Managed
{
	//! Metres the key goes through, and the shortest and the longest range. The real one finds a tank at 12 km.
	protected static const ref array<int> RANGES = {2000, 5000, 10000};

	//! What the player has chosen last, for the next helicopter
	protected static int s_iRange = 5000;

	//------------------------------------------------------------------------------------------------
	//! \param[out] parts what the radar needs (FindParts)
	//! \return null for a helicopter without a radar
	static RIS_RadarKind Find(notnull IEntity vehicle, out array<IEntity> parts)
	{
		array<ref RIS_RadarKind> kinds = {new RIS_RadarKind(), new RIS_Ah64RadarKind()};
		foreach (RIS_RadarKind kind : kinds)
		{
			parts = kind.FindParts(vehicle);
			if (!parts.IsEmpty())
				return kind;
		}

		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! \return parts by which it knows its helicopter, a destroyed one loses them. None for a helicopter of another kind.
	array<IEntity> FindParts(notnull IEntity vehicle)
	{
		return RIS_Screen.FindParts(vehicle, RIS_Ka52Screens.OUTER_PARTS);
	}

	//------------------------------------------------------------------------------------------------
	//! Is asked in every frame. Without the antenna the crew still has its targets from the map and from what is remembered.
	//! \return false while the helicopter has no antenna, or not any more
	bool HasAntenna(notnull IEntity vehicle)
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return degrees from the nose to either edge of the sector
	float GetSector()
	{
		return 60;
	}

	//------------------------------------------------------------------------------------------------
	//! \return seconds for the way from edge to edge
	float GetSweepTime()
	{
		return 2;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the antenna is, in the coordinates of the helicopter
	vector GetAntenna()
	{
		return "0 1.2 4.5";
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when the gunner works with the radar as well and shares their target with the pilot
	bool HasGunner()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where the camera for the screens stands in the world
	vector GetCameraWindow(notnull IEntity vehicle)
	{
		return RIS_NoseCamera.GetWindow(vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that camera can turn to a place and is near enough
	bool IsInCameraReach(notnull IEntity vehicle, vector position)
	{
		return RIS_NoseCamera.IsInReach(vehicle, position);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that camera is the one of the gunner, so that it looks where the gunner does while somebody sits there
	bool IsCameraShared()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what draws into the picture of the gunner's camera
	RIS_GunnerSight CreateGunnerSight()
	{
		return new RIS_GunnerSight();
	}

	//------------------------------------------------------------------------------------------------
	//! \return the range that comes nearest to the wanted one
	int GetRange(int wanted)
	{
		return Math.ClampInt(wanted, GetRanges()[0], GetRanges()[GetRanges().Count() - 1]);
	}

	//------------------------------------------------------------------------------------------------
	array<int> GetRanges()
	{
		return RANGES;
	}

	//------------------------------------------------------------------------------------------------
	int GetLastRange()
	{
		return s_iRange;
	}

	//------------------------------------------------------------------------------------------------
	void KeepRange(int range)
	{
		s_iRange = range;
	}
}
