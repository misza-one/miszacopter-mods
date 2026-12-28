//! Finds the direction in which the rockets have to point to hit a target.
class RIS_Steering
{
	//! Degrees, no helicopter holds its nose higher than that
	protected static const float MAX_PITCH = 35;

	//! Degrees between the tries of a new search
	protected static const float SEARCH_STEP = 2;

	//! Degrees the nose is raised by to see what that does at the target
	protected static const float SLOPE_STEP = 0.25;

	//! Metres the rocket has to come up at the target, per degree and per metre of distance.
	//! Less means that raising the nose does not bring the rocket further any more.
	protected static const float MIN_SLOPE = 0.004;

	// The direction is corrected until the last correction was small, in degrees
	protected static const float PRECISION = 0.01;
	protected static const float LARGEST_CORRECTION = 3;
	protected static const int MAX_CORRECTIONS = 4;

	//! A target that jumps this many metres is a new one
	protected static const float NEW_TARGET = 50;

	//! Seconds between searches while the target is out of reach
	protected static const float RETRY = 0.5;

	//! Seconds between looks for obstacles on the way
	protected static const float LOOK_INTERVAL = 0.1;

	//! Unit vector in the world
	vector m_vDirection;

	//! Where the target will be when the shot gets there
	vector m_vAim;

	//! False when the target is out of reach
	bool m_bFound;

	//! True when a hill, a building or a tree is in the way
	bool m_bBlocked;

	protected RIS_RocketParams m_Params;
	protected vector m_vPosition;
	protected vector m_vVelocity;
	protected vector m_vWind;
	protected vector m_vTarget;
	protected float m_fYaw;
	protected float m_fPitch;
	protected float m_fFlightTime;
	protected float m_fNextSearch;
	protected float m_fNextLook;
	protected bool m_bWasBlocked;
	protected ref RIS_FlightPass m_Pass = new RIS_FlightPass();
	protected ref RIS_FlightPass m_Higher = new RIS_FlightPass();

	//------------------------------------------------------------------------------------------------
	//! \param[in] obstacles what can be between the helicopter and the target
	//! \param[in] params type of rocket or shell
	//! \param[in] position where the shots leave the weapon
	//! \param[in] velocity velocity of the helicopter there
	//! \param[in] target place to hit
	//! \param[in] targetVelocity velocity of the target
	//! \param[in] time world time in seconds
	void Update(notnull RIS_Obstacles obstacles, notnull RIS_RocketParams params, vector position, vector velocity, vector target, vector targetVelocity, float time)
	{
		m_vPosition = position;
		m_vVelocity = velocity;
		m_vWind = RIS_RocketSimulator.GetWind();

		// Start again for a new target, and for another weapon
		if (params != m_Params || vector.Distance(target, m_vTarget) > NEW_TARGET)
		{
			m_Params = params;
			m_bFound = false;
			m_fFlightTime = 0;
			m_fNextSearch = time;
			m_fNextLook = time;

			// The first look at a new target counts at once
			m_bBlocked = false;
			m_bWasBlocked = true;
		}

		m_vTarget = target;
		vector aim = target + targetVelocity * m_fFlightTime;
		m_vAim = aim;
		if (!m_bFound)
		{
			if (time < m_fNextSearch)
				return;

			m_fNextSearch = time + RETRY;
			if (!Search(aim))
				return;
		}

		m_bFound = Correct(aim);
		if (m_bFound && time >= m_fNextLook)
		{
			m_fNextLook = time + LOOK_INTERVAL;
			Look(obstacles, aim);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Start with the straight line to the target and raise the nose until the rocket flies over it
	protected bool Search(vector aim)
	{
		vector line = aim - m_vPosition;
		m_fYaw = Math.Atan2(line[0], line[2]) * Math.RAD2DEG;
		m_fPitch = Math.Atan2(line[1], vector.DistanceXZ(aim, m_vPosition)) * Math.RAD2DEG;
		while (m_fPitch < MAX_PITCH)
		{
			Try(m_fPitch, aim, null, m_Pass);
			if (m_Pass.m_bReached && m_Pass.m_fHeight >= 0)
				return true;

			m_fPitch += SEARCH_STEP;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the target is out of reach
	protected bool Correct(vector aim)
	{
		float distance = vector.DistanceXZ(m_vPosition, aim);
		for (int i = 0; i < MAX_CORRECTIONS; i++)
		{
			Try(m_fPitch, aim, null, m_Pass);
			Try(m_fPitch + SLOPE_STEP, aim, null, m_Higher);
			float slope = (m_Higher.m_fHeight - m_Pass.m_fHeight) / SLOPE_STEP;
			if (!m_Pass.m_bReached || !m_Higher.m_bReached || slope < distance * MIN_SLOPE)
				return false;

			float raise = Math.Clamp(-m_Pass.m_fHeight / slope, -LARGEST_CORRECTION, LARGEST_CORRECTION);
			float turn = -Math.Atan2(m_Pass.m_fSide, distance) * Math.RAD2DEG;
			m_fPitch += raise;
			m_fYaw += turn;
			if (Math.AbsFloat(raise) < PRECISION && Math.AbsFloat(turn) < PRECISION)
				break;
		}

		m_fFlightTime = m_Pass.m_fTime;
		m_vDirection = GetDirection(m_fPitch);
		return m_fPitch < MAX_PITCH;
	}

	//------------------------------------------------------------------------------------------------
	//! One look alone does not count, or the mark would flicker while the rockets just clear a tree
	protected void Look(notnull RIS_Obstacles obstacles, vector aim)
	{
		Try(m_fPitch, aim, obstacles, m_Pass);
		if (m_Pass.m_bBlocked == m_bWasBlocked)
			m_bBlocked = m_bWasBlocked;

		m_bWasBlocked = m_Pass.m_bBlocked;
	}

	//------------------------------------------------------------------------------------------------
	protected void Try(float pitch, vector aim, RIS_Obstacles obstacles, notnull RIS_FlightPass pass)
	{
		RIS_RocketSimulator.FlyPast(m_Params, m_vPosition, GetDirection(pitch), m_vVelocity, m_vWind, aim, obstacles, pass);
	}

	//------------------------------------------------------------------------------------------------
	protected vector GetDirection(float pitch)
	{
		float yaw = m_fYaw * Math.DEG2RAD;
		float flat = Math.Cos(pitch * Math.DEG2RAD);
		return Vector(Math.Sin(yaw) * flat, Math.Sin(pitch * Math.DEG2RAD), Math.Cos(yaw) * flat);
	}
}
