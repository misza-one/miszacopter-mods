//! The sight in the nose of the AH-64D (TADS) on the displays of the crew. It is the one the gunner looks through with the camera of WCS,
//! so it shows what the turret points at, and when the gunner moves the picture the turret moves. While nobody sits there the pilot has
//! it alone: then the picture turns by itself from the same place, as that of the Ka-52, and the turret stays as it is. A turret without
//! a gunner belongs to the server, and a guest could not turn it.
class RIS_TadsCamera : RIS_NoseCamera
{
	//! How far the turret turns, in degrees
	static const float MOST_SIDE = 110;
	static const float MOST_UP = 8;
	static const float MOST_DOWN = -60;

	//! Where it stands, in the helicopter's own coordinates, measured in the game
	protected static const vector PLACE = "0 0.976 3.725";

	//! Metres from the camera to where its picture begins
	protected static const float BEGIN = 1;

	//------------------------------------------------------------------------------------------------
	override protected bool CanTurnTo(notnull IEntity vehicle, vector position)
	{
		return IsInSight(vehicle, m_mStand[3], position);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] window where the sight stands in the world
	//! \return true when it can turn to that place and is near enough
	static bool IsInSight(notnull IEntity vehicle, vector window, vector position)
	{
		vector way = vehicle.VectorToLocal(position - window);
		float distance = way.Length();
		if (distance < 1 || distance > REACH)
			return false;

		float elevation = Math.Asin(way[1] / distance) * Math.RAD2DEG;
		return Math.AbsFloat(Math.Atan2(way[0], way[2])) * Math.RAD2DEG <= MOST_SIDE && elevation >= MOST_DOWN && elevation <= MOST_UP;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where it stands in the world, for who has no turret at hand
	static vector GetPlaceOf(notnull IEntity vehicle)
	{
		return vehicle.CoordToParent(PLACE);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while somebody sits at the sight, a player or not. Then it is theirs.
	static bool IsTaken(notnull RIS_ScreenState state)
	{
		return state.m_bIsGunner || state.m_Gunner && state.m_Gunner.IsManned();
	}

	//------------------------------------------------------------------------------------------------
	override protected vector FindWindow(notnull RIS_ScreenState state)
	{
		vector eye[4];
		if (state.m_Gunner && state.m_Gunner.GetLine(eye))
			return eye[3];

		return GetPlaceOf(state.m_Vehicle);
	}

	//------------------------------------------------------------------------------------------------
	override protected void GetLimits(out float side, out float lowest, out float highest)
	{
		side = MOST_SIDE;
		lowest = MOST_DOWN;
		highest = MOST_UP;
	}

	//------------------------------------------------------------------------------------------------
	override protected float FindNear(vector window, vector line, float view)
	{
		return BEGIN;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] way does not matter while somebody sits at the sight, the turret knows what it follows
	override void Update(notnull RIS_ScreenState state, int way, float view)
	{
		if (!IsTaken(state))
		{
			super.Update(state, way, view);
			return;
		}

		FollowSun(state);
		m_bTracks = false;
		m_bOnPlace = false;
		RIS_GunnerCamera sight = state.m_Gunner;
		if (!sight)
			return;

		if (state.m_bIsGunner && (m_fMoveRight != 0 || m_fMoveUp != 0))
			sight.Push(Vector(m_fMoveRight, m_fMoveUp, 0));

		m_fMoveRight = 0;
		m_fMoveUp = 0;
		vector eye[4];
		if (!sight.GetLine(eye))
			return;

		vector window = eye[3];
		vector line = eye[2].Normalized();
		vector local = state.m_Vehicle.VectorToLocal(line);
		m_fAzimuth = Math.Atan2(local[0], local[2]) * Math.RAD2DEG;
		m_fElevation = Math.Asin(Math.Clamp(local[1], -1, 1)) * Math.RAD2DEG;

		IEntity followed;
		vector goal;
		float distance = REACH;
		if (sight.GetFollowed(followed, goal))
		{
			m_bTracks = followed != null;
			m_bOnPlace = !m_bTracks;
			distance = vector.Distance(window, goal);
		}

		Measure(window, line, distance, state.m_fPassed);
		m_vLine = line;
		if (m_bTracks)
			m_vPlace = goal;
		else if (m_fRange >= 0)
			m_vPlace = window + line * m_fRange;
		else
			m_vPlace = window + line * REACH;

		m_World.SetCameraVerticalFOV(NUMBER, view);
		m_World.SetCameraNearPlane(NUMBER, BEGIN);
		m_World.SetCameraEx(NUMBER, eye);
		Math3D.MatrixCopy(eye, m_mStand);
		m_fHalf = Math.Tan(view * 0.5 * Math.DEG2RAD);
	}
}
