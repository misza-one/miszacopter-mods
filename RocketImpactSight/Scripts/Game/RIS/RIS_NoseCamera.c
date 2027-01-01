//! The camera in the nose, for a screen in the cockpit. It always stands at its window. The game draws far vehicles in it
//! only when the picture has many pixels, which RIS_Screen takes care of.
class RIS_NoseCamera : Managed
{
	//! Number of the camera in the world. The game uses the lower ones.
	static const int NUMBER = 9;

	//! Ways to point it
	static const int TRACK = 0;
	static const int OBSERVE = 1;
	static const int AHEAD = 2;

	//! Its window, in the helicopter's own coordinates
	protected static const vector WINDOW = "0 0.6 4.6";

	//! How far it turns, in degrees, and how many of them in a second
	static const float SIDE = 135;
	static const float HIGHEST = 20;
	static const float LOWEST = -80;
	protected static const float SPEED = 90;

	//! Looking ahead it points a little below the nose, as the tangent of that angle, because there is only sky before it
	protected static const float AHEAD_DOWN = 0.05;

	//! Metres it can see
	protected static const float REACH = 10000;

	//! Looking ahead it is steady while the nose swings a little: seconds in which it follows the nose, and degrees it may
	//! stay behind
	protected static const float STEADY_TIME = 1;
	protected static const float STEADY_MOST = 3;

	//! Seconds until something that hides the target counts, or that it is gone
	protected static const float DELAY = 0.3;

	//! A place that is this much nearer than the target hides it
	protected static const float DEPTH = 15;

	//! Degrees below the nose, and to its sides, where the cockpit begins
	protected static const float COCKPIT_LOWER = -12;
	protected static const float COCKPIT_SIDE = 60;

	//! Beyond these degrees to the side and up it would see its own helicopter, with all that shines in the cockpit. The
	//! picture begins behind it then, in metres. Near the ground it begins before the ground, in parts of the way to there.
	protected static const float NEAR = 0.5;
	protected static const float OWN_SIDE = 60;
	protected static const float OWN_UP = 8;
	protected static const float OWN_END = 16;

	//! Ahead it would see the picture of the pilot's head-up display, which stands before the nose. So the picture begins
	//! behind that, in metres.
	protected static const float HUD_END = 7;

	protected static const float BEFORE_GROUND = 0.8;

	//! Smallest vehicle it can catch, as a part of the height of the picture
	protected static const float SMALLEST = 0.01;

	//! Effects: black and white by day and at night, when the usual exposure would make everything white, and heat
	protected static const ResourceName TELEVISION = "{6469A303B934B00A}Assets/RIS_Television.emat";
	protected static const ResourceName TELEVISION_NIGHT = "{6469A303B934B00B}Assets/RIS_TelevisionNight.emat";

	//! Its picture of the heat has a fixed range of temperatures. Where the game chooses the range by itself, it has none for some
	//! pictures, and they flash. The greys follow the sun instead.
	protected static const ResourceName HEAT = "{6469A303B93E0009}Assets/RIS_TadsHeat.emat";
	protected static const int TELEVISION_PRIORITY = 8;
	protected static const int HEAT_PRIORITY = 9;

	//! Daylight below which it is night for the television
	protected static const float DUSK = 0.3;

	protected BaseWorld m_World;
	protected ref RIS_Obstacles m_Obstacles;
	protected bool m_bHeat;
	protected bool m_bNight;
	protected ref RIS_HeatScale m_Greys;

	//! The place it watches while the player looks elsewhere
	protected vector m_vWatched;
	protected bool m_bWatches;

	//! The place it stays on instead of following a target. When it is only where the last target was, it leaves it for
	//! the next one.
	protected vector m_vHeld;
	protected bool m_bKept;
	bool m_bHolds;

	//! Where the target was in the last picture, whether there was one, and its number
	protected vector m_vTarget;
	protected bool m_bHadTarget;
	protected int m_iShown;

	//! The place in the middle of the picture, and the unit vector to there
	protected vector m_vPlace;
	protected vector m_vLine;

	//! Degrees by which the player moves it, and whether that is the place it watches for their head
	protected float m_fMoveRight;
	protected float m_fMoveUp;
	protected bool m_bMovesWatched;

	//! The unit vector ahead while it looks there, otherwise zero
	protected vector m_vAhead;

	//! Its axes and its place in the world, and the tangent of half its view
	protected vector m_mStand[4];
	protected float m_fHalf;

	//! How long the target has been hidden or free, unlike what m_bHidden says
	protected float m_fHiding;

	//! Where it points, in degrees to the right of the nose and up
	float m_fAzimuth;
	float m_fElevation;

	//! Metres to what is in the middle of the picture, -1 for the sky
	float m_fRange = -1;

	//! True while it follows a vehicle, and while something else hides that. And while it looks at the place that is the
	//! target.
	bool m_bTracks;
	bool m_bHidden;
	bool m_bOnPlace;

	//------------------------------------------------------------------------------------------------
	void RIS_NoseCamera(notnull IEntity vehicle)
	{
		m_World = vehicle.GetWorld();
		m_Obstacles = new RIS_Obstacles(m_World, vehicle);
		m_World.SetCameraType(NUMBER, CameraType.PERSPECTIVE);
		m_World.SetCameraNearPlane(NUMBER, NEAR);
		m_World.SetCameraFarPlane(NUMBER, REACH);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] day 1 by day, 0 at night
	protected void SetDay(float day)
	{
		bool isNight = day < DUSK;
		if (isNight == m_bNight)
			return;

		m_bNight = isNight;
		SetHeat(m_bHeat);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which its picture is on a screen
	protected void FollowSun(notnull RIS_ScreenState state)
	{
		SetDay(state.m_fDay);
		if (!m_bHeat)
			return;

		if (!m_Greys)
			m_Greys = new RIS_HeatScale(HEAT);

		m_Greys.Update(state);
	}

	//------------------------------------------------------------------------------------------------
	void SetHeat(bool isHeat)
	{
		m_bHeat = isHeat;
		if (isHeat)
		{
			m_World.SetCameraPostProcessEffect(NUMBER, TELEVISION_PRIORITY, PostProcessEffectType.HDR, string.Empty);
			m_World.SetCameraPostProcessEffect(NUMBER, HEAT_PRIORITY, PostProcessEffectType.ThermalImaging, HEAT);
		}
		else
		{
			m_World.SetCameraPostProcessEffect(NUMBER, HEAT_PRIORITY, PostProcessEffectType.ThermalImaging, string.Empty);
			ResourceName television = TELEVISION;
			if (m_bNight)
				television = TELEVISION_NIGHT;

			m_World.SetCameraPostProcessEffect(NUMBER, TELEVISION_PRIORITY, PostProcessEffectType.HDR, television);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return its window in the world
	static vector GetWindow(notnull IEntity vehicle)
	{
		return vehicle.CoordToParent(WINDOW);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when it can turn to that place and is near enough
	static bool IsInReach(notnull IEntity vehicle, vector position)
	{
		vector local = vehicle.CoordToLocal(position) - WINDOW;
		float distance = local.Length();
		if (distance < 1 || distance > REACH)
			return false;

		float elevation = Math.Asin(local[1] / distance) * Math.RAD2DEG;
		return Math.AbsFloat(Math.Atan2(local[0], local[2])) * Math.RAD2DEG <= SIDE && elevation >= LOWEST && elevation <= HIGHEST;
	}

	//------------------------------------------------------------------------------------------------
	protected bool CanTurnTo(notnull IEntity vehicle, vector position)
	{
		return IsInReach(vehicle, position);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place the place in the middle of the picture
	//! \return false when there is only the sky
	bool GetPlace(out vector place)
	{
		place = m_vPlace;
		return m_fRange >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true while it stays on a place the player has chosen
	bool IsHeldByPlayer()
	{
		return m_bHolds && !m_bKept;
	}

	//------------------------------------------------------------------------------------------------
	//! Forget the place it stays on, and where the last target was
	void Leave()
	{
		m_bHolds = false;
		m_bHadTarget = false;
		m_iShown = 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Look at the place in the middle of the picture until the player looks somewhere else
	void Watch()
	{
		m_vWatched = m_vPlace;
		m_bWatches = true;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] right,up degrees
	//! \param[in] isWatched true for the place it watches, false to stay on the new one
	void Move(float right, float up, bool isWatched)
	{
		m_fMoveRight = right;
		m_fMoveUp = up;
		m_bMovesWatched = isWatched;
	}

	//------------------------------------------------------------------------------------------------
	//! What the player sees in the picture and the helicopter from its window
	//! \param[in] passed what does not count
	//! \param[in] right,up largest distance from the middle, as parts of half the height of the picture
	//! \return nearest to the middle, null when there is nothing
	IEntity FindVehicle(notnull array<IEntity> passed, float right, float up)
	{
		if (m_fHalf <= 0)
			return null;

		IEntity nearest;
		float least = float.MAX;
		IEntity own = m_Obstacles.GetCarrier();
		foreach (IEntity vehicle : RIS_Radar.GetVehicles())
		{
			if (!vehicle || vehicle == own || vehicle.GetWorld() != m_World || passed.Contains(vehicle) || RIS_Radar.IsDestroyed(vehicle))
				continue;

			vector middle = RIS_Radar.GetMiddle(vehicle);
			vector way = middle - m_mStand[3];
			float ahead = vector.Dot(way, m_mStand[2]);
			if (ahead <= 1)
				continue;

			vector low, high;
			vehicle.GetBounds(low, high);
			float shown = ahead * m_fHalf;
			float size = Math.Max(high[0] - low[0], high[2] - low[2]) * 0.5 / shown;
			float x = Math.AbsFloat(vector.Dot(way, m_mStand[0])) / shown;
			float y = Math.AbsFloat(vector.Dot(way, m_mStand[1])) / shown;
			if (size < SMALLEST || x > right + size || y > up + size)
				continue;

			float away = x * x + y * y;
			if (away >= least || !CanTurnTo(own, middle) || !m_Obstacles.CanWatch(m_mStand[3], vehicle))
				continue;

			least = away;
			nearest = vehicle;
		}

		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which its picture is on a screen
	//! \param[in] way TRACK, OBSERVE or AHEAD
	//! \param[in] view degrees from the lower to the upper edge of the picture
	void Update(notnull RIS_ScreenState state, int way, float view)
	{
		FollowSun(state);
		vector window = FindWindow(state);
		vector goal;
		m_bTracks = false;
		m_bOnPlace = false;
		vector line;
		bool isAhead;
		bool isMoved = m_fMoveRight != 0 || m_fMoveUp != 0;
		if (isMoved)
		{
			line = GetMoved(window);
			m_fMoveRight = 0;
			m_fMoveUp = 0;
		}
		else if (FindGoal(state, way, window, goal))
		{
			line = goal - window;
			line.Normalize();
		}
		else
		{
			line = GetSteady(state.m_Vehicle.VectorToParent(Vector(0, -AHEAD_DOWN, 1).Normalized()), state.m_fPassed);
			isAhead = true;
		}

		if (!isAhead)
			m_vAhead = vector.Zero;

		line = Turn(state, line);
		float distance = REACH;
		if (m_bTracks)
			distance = vector.Distance(window, goal);

		Measure(window, line, distance, state.m_fPassed);
		m_vLine = line;
		if (m_bTracks)
			m_vPlace = goal;
		else if (m_fRange >= 0)
			m_vPlace = window + line * m_fRange;
		else
			m_vPlace = window + line * REACH;

		if (isMoved && m_bMovesWatched)
			Watch();
		else if (isMoved)
			Stay();

		vector place[4];
		Math3D.DirectionAndUpMatrix(line, vector.Up, place);
		place[3] = window;
		m_World.SetCameraVerticalFOV(NUMBER, view);
		m_World.SetCameraNearPlane(NUMBER, FindNear(window, line, view));
		m_World.SetCameraEx(NUMBER, place);
		Math3D.MatrixCopy(place, m_mStand);
		m_fHalf = Math.Tan(view * 0.5 * Math.DEG2RAD);
	}

	//------------------------------------------------------------------------------------------------
	//! \return where it stands in the world
	protected vector FindWindow(notnull RIS_ScreenState state)
	{
		return GetWindow(state.m_Vehicle);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] side,lowest,highest degrees it turns to both sides, down and up
	protected void GetLimits(out float side, out float lowest, out float highest)
	{
		side = SIDE;
		lowest = LOWEST;
		highest = HIGHEST;
	}

	//------------------------------------------------------------------------------------------------
	//! \return metres from the camera to where its picture begins
	protected float FindNear(vector window, vector line, float view)
	{
		float end = OWN_END;
		if (Math.AbsFloat(m_fAzimuth) < OWN_SIDE && m_fElevation < OWN_UP)
			end = HUD_END;

		// How deep the ground at the lower edge of the picture lies in it
		float half = view * 0.5 * Math.DEG2RAD;
		float down = half - Math.Asin(Math.Clamp(line[1], -1, 1));
		if (down <= 0)
			return end;

		float ground = m_Obstacles.GetHeight(window) / Math.Max(Math.Sin(down), 0.001) * Math.Cos(half);
		return Math.Clamp(ground * BEFORE_GROUND, NEAR, end);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] nose unit vector ahead
	//! \return where to look instead, so that the picture does not swing with the helicopter
	protected vector GetSteady(vector nose, float passed)
	{
		if (m_vAhead == vector.Zero)
			m_vAhead = nose;

		float part = Math.Min(passed / STEADY_TIME, 1);
		float behind = Math.Acos(Math.Clamp(vector.Dot(m_vAhead, nose), -1, 1)) * Math.RAD2DEG;
		if (behind > STEADY_MOST)
			part = Math.Max(part, 1 - STEADY_MOST / behind);

		m_vAhead = vector.Lerp(m_vAhead, nose, part);
		m_vAhead.Normalize();
		return m_vAhead;
	}

	//------------------------------------------------------------------------------------------------
	//! Also on a place in the sky, so that the player can go on moving it from there
	protected void Stay()
	{
		m_vHeld = m_vPlace;
		m_bHolds = true;
		m_bKept = false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return unit vector to where the player has moved the middle of the picture
	protected vector GetMoved(vector window)
	{
		// From a place in the world, because the helicopter goes on flying meanwhile
		vector line = m_vPlace - window;
		line.Normalize();
		if (vector.Dot(line, m_vLine) < 0.99)
			line = m_vLine;

		float up = Math.Clamp(Math.Asin(Math.Clamp(line[1], -1, 1)) * Math.RAD2DEG + m_fMoveUp, -89, 89) * Math.DEG2RAD;
		float side = Math.Atan2(line[0], line[2]) + m_fMoveRight * Math.DEG2RAD / Math.Max(Math.Cos(up), 0.1);
		return Vector(Math.Sin(side) * Math.Cos(up), Math.Sin(up), Math.Cos(side) * Math.Cos(up));
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] goal place in the world it should show
	//! \return false when it should look ahead
	protected bool FindGoal(notnull RIS_ScreenState state, int way, vector window, out vector goal)
	{
		if (way == OBSERVE)
		{
			if (IsLookingOut(state))
			{
				float far = m_Obstacles.MeasureView(state.m_vEye, state.m_vLook, REACH);
				if (far < 0)
					far = REACH;

				m_vWatched = state.m_vEye + state.m_vLook * far;
				m_bWatches = true;
			}

			goal = m_vWatched;
			return m_bWatches;
		}

		if (way != TRACK)
			return false;

		// A gunner whose target is gone is not taken back to an older one of the pilot
		bool isVehicle;
		int number;
		bool hasTarget = state.m_Radar && state.m_Radar.GetShown(goal, isVehicle, number) && number >= m_iShown;
		if (hasTarget)
		{
			m_vTarget = goal;
			m_iShown = number;
			if (m_bKept)
				m_bHolds = false;
		}
		else if (m_bHadTarget && !m_bHolds)
		{
			// The target is destroyed or lost. The picture must not swing to somewhere else by itself.
			m_vHeld = m_vTarget;
			m_bHolds = true;
			m_bKept = true;
		}

		m_bHadTarget = hasTarget;
		if (m_bHolds)
		{
			goal = m_vHeld;
			return true;
		}

		if (hasTarget)
		{
			m_bTracks = isVehicle;
			m_bOnPlace = !m_bTracks;
			return true;
		}

		// Without a target it shows what the other one of the crew looks at. An AI turns its camera all the time.
		vector eye[4];
		if (!state.m_Gunner || !state.m_Gunner.IsMannedByPlayer() || !state.m_Gunner.GetLine(eye))
			return false;

		goal = window + eye[2] * REACH;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false while the player looks at the cockpit, for example at this picture
	protected bool IsLookingOut(notnull RIS_ScreenState state)
	{
		if (state.m_bAtScreens)
			return false;

		vector look = state.m_Vehicle.VectorToLocal(state.m_vLook);
		float side = Math.AbsFloat(Math.Atan2(look[0], look[2])) * Math.RAD2DEG;
		return side > COCKPIT_SIDE || Math.Asin(look[1]) * Math.RAD2DEG > COCKPIT_LOWER;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] line unit vector to where it should look
	//! \return unit vector to where it looks now
	protected vector Turn(notnull RIS_ScreenState state, vector line)
	{
		vector local = state.m_Vehicle.VectorToLocal(line);
		float azimuth = Math.Atan2(local[0], local[2]) * Math.RAD2DEG;
		float elevation = Math.Asin(Math.Clamp(local[1], -1, 1)) * Math.RAD2DEG;
		float side, lowest, highest;
		GetLimits(side, lowest, highest);
		float right = Math.Clamp(azimuth, -side, side) - m_fAzimuth;
		float up = Math.Clamp(elevation, lowest, highest) - m_fElevation;
		float step = SPEED * state.m_fPassed;
		m_fAzimuth += Math.Clamp(right, -step, step);
		m_fElevation += Math.Clamp(up, -step, step);
		if (Math.AbsFloat(m_fAzimuth - azimuth) < 0.01 && Math.AbsFloat(m_fElevation - elevation) < 0.01)
			return line;

		float flat = Math.Cos(m_fElevation * Math.DEG2RAD);
		local[0] = Math.Sin(m_fAzimuth * Math.DEG2RAD) * flat;
		local[1] = Math.Sin(m_fElevation * Math.DEG2RAD);
		local[2] = Math.Cos(m_fAzimuth * Math.DEG2RAD) * flat;
		m_bTracks = false;
		m_bOnPlace = false;
		return state.m_Vehicle.VectorToParent(local);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] distance metres to the target, or as far as it can see
	protected void Measure(vector window, vector line, float distance, float passed)
	{
		m_fRange = m_Obstacles.MeasureView(window, line, REACH);
		bool isHidden = m_bTracks && m_fRange >= 0 && m_fRange < distance - DEPTH;
		if (isHidden == m_bHidden)
			m_fHiding = 0;
		else
			m_fHiding += passed;

		if (m_fHiding > DELAY)
			m_bHidden = isHidden;
	}
}
