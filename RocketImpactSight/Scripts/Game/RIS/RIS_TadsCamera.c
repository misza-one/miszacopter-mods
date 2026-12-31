//! The sight in the nose of the AH-64D (TADS) on the display between the hands of the gunner. It is the one the gunner looks through with
//! the camera of WCS, so it shows what the turret points at, and whatever moves the picture moves the turret.
class RIS_TadsCamera : RIS_NoseCamera
{
	//! How far the turret turns, in degrees
	static const float MOST_SIDE = 110;
	static const float MOST_UP = 8;
	static const float MOST_DOWN = -60;

	//! Its picture of the heat has a fixed range of temperatures. Where the game chooses the range by itself, as in the camera of the
	//! Ka-52, it has none for some pictures, and they flash.
	protected static const ResourceName FIXED_HEAT = "{6469A303B93E0009}Assets/RIS_TadsHeat.emat";

	//! Metres from the camera to where its picture begins
	protected static const float BEGIN = 1;

	//------------------------------------------------------------------------------------------------
	override protected ResourceName GetHeat()
	{
		return FIXED_HEAT;
	}

	//------------------------------------------------------------------------------------------------
	override protected bool CanTurnTo(notnull IEntity vehicle, vector position)
	{
		vector way = vehicle.VectorToLocal(position - m_mStand[3]);
		float distance = way.Length();
		if (distance < 1 || distance > REACH)
			return false;

		float elevation = Math.Asin(way[1] / distance) * Math.RAD2DEG;
		return Math.AbsFloat(Math.Atan2(way[0], way[2])) * Math.RAD2DEG <= MOST_SIDE && elevation >= MOST_DOWN && elevation <= MOST_UP;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] way does not matter here, the turret knows what it follows
	override void Update(notnull RIS_ScreenState state, int way, float view)
	{
		SetDay(state.m_fDay);
		m_bTracks = false;
		m_bOnPlace = false;
		RIS_GunnerCamera sight = state.m_Gunner;
		if (!sight)
			return;

		if (m_fMoveRight != 0 || m_fMoveUp != 0)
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
