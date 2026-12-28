//! Where and when a rocket or a shell fired right now would come down.
class RIS_FlightResult
{
	bool m_bHit;
	vector m_vImpact;
	float m_fTime;

	//! Where the rocket comes down to the height of the target, or the impact if it hits something
	//! before that. It tells how well a target above the ground is hit, like a roof or a vehicle.
	vector m_vLevel;
}

//! How a rocket passes a target.
class RIS_FlightPass
{
	//! False when the rocket falls down long before the target
	bool m_bReached;

	//! True when a hill, a building or a tree is in the way, or so close to it that it stops a part of the salvo
	bool m_bBlocked;

	//! Seconds until the rocket is at the target
	float m_fTime;

	//! Metres above the target, negative below it
	float m_fHeight;

	//! Metres to the right of the target, negative to the left
	float m_fSide;
}

//! Repeats the engine's own flight of rockets, because the game has no ballistic table for those of
//! helicopters, and of gun shells. The laws were measured on real ones launched in the game.
class RIS_RocketSimulator
{
	protected static const float GRAVITY = 9.81;

	//! The engine moves missiles and shells 30 times per second
	protected static const float ENGINE_STEP = 0.033333;

	//! Engine steps covered at once when the direction of the rocket body no longer matters
	protected static const int COAST_STEPS = 3;

	//! Thrust fades to zero over this last part of the burn
	protected static const float FADE_PART = 0.25;

	// Moment that turns the rocket into the airflow: in slow air, growth with speed, growth with side flow
	protected static const float TURN_BASE = 0.04075;
	protected static const float TURN_PER_SPEED = 0.00000396;
	protected static const float TURN_PER_SIDE_SPEED = 0.0006814;

	//! Above this speed the moment grows even faster
	protected static const float TURN_FAST_SPEED = 424;
	protected static const float TURN_FAST_GROWTH = 0.002;

	//! Smallest inertia the engine gives to a body, every rocket has it around its long axis
	protected static const float MIN_INERTIA = 0.1;

	//! The engine adds this to the length of a body when it works out the inertia
	protected static const float INERTIA_MARGIN = 0.08;

	//! A rocket this many metres below the target will not reach it any more
	protected static const float LOST_HEIGHT = 1500;

	//! What stands this close to the target is not in the way: metres, and a part of the distance
	protected static const float NEAR_TARGET = 50;
	protected static const float NEAR_TARGET_PART = 0.04;

	//! The rockets of a salvo spread. Free metres they need around the middle: per metre from the
	//! helicopter, per metre from the target, and never more than the last number.
	protected static const float ROOM_PART = 0.0045;
	protected static const float ROOM_PART_TARGET = 0.02;
	protected static const float MOST_ROOM = 1.5;

	//! Seconds of the flight between two looks for objects in the way. The track is almost straight in that time.
	protected static const float LOOK_STEP = 0.25;

	protected static ref RIS_RocketSimulator s_Flight = new RIS_RocketSimulator();

	protected RIS_RocketParams m_Params;
	protected vector m_vPosition;
	protected vector m_vPrevious;
	protected vector m_vVelocity;
	protected vector m_vBody;
	protected vector m_vTurn;
	protected vector m_vAir;
	protected float m_fTime;
	protected float m_fStep;
	protected float m_fPath;
	protected float m_fBurnout;
	protected float m_fSlowTurn;
	protected float m_fFastTurn;

	//! Up to here there is no object in the way
	protected vector m_vFree;
	protected float m_fFreeTime;

	//------------------------------------------------------------------------------------------------
	//! \param[in] params rocket type
	//! \param[in] position where the rocket leaves the pod
	//! \param[in] direction unit vector along the rocket
	//! \param[in] carrierVelocity velocity of the helicopter
	//! \param[in] wind velocity of the air
	//! \param[in] obstacles ground and objects to hit
	//! \param[out] result filled with the impact point
	//! \param[in] level height of the target above the sea
	static void Fly(notnull RIS_RocketParams params, vector position, vector direction, vector carrierVelocity, vector wind, notnull RIS_Obstacles obstacles, notnull RIS_FlightResult result, float level = -float.MAX)
	{
		s_Flight.Launch(params, position, direction, carrierVelocity, wind);
		s_Flight.FindImpact(obstacles, result, level);
	}

	//------------------------------------------------------------------------------------------------
	//! Fly past a target as if nothing could stop the rocket
	//! \param[in] target place to compare the track with
	//! \param[in] obstacles ground and objects to look for on the way, or null
	//! \param[out] pass filled with how the rocket passes the target
	static void FlyPast(notnull RIS_RocketParams params, vector position, vector direction, vector carrierVelocity, vector wind, vector target, RIS_Obstacles obstacles, notnull RIS_FlightPass pass)
	{
		s_Flight.Launch(params, position, direction, carrierVelocity, wind);
		s_Flight.FindPass(target, obstacles, pass);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] distance metres to the target
	//! \return metres before the target where the way to it ends
	static float GetNearTarget(float distance)
	{
		return Math.Max(NEAR_TARGET, distance * NEAR_TARGET_PART);
	}

	//------------------------------------------------------------------------------------------------
	protected void Launch(notnull RIS_RocketParams params, vector position, vector direction, vector carrierVelocity, vector wind)
	{
		m_Params = params;
		m_vPosition = position;
		m_vVelocity = direction * params.m_fInitSpeed + carrierVelocity * params.m_fCarrierSpeedShare;
		m_vBody = direction;
		m_vTurn = vector.Zero;
		m_vAir = wind * params.m_fWindInfluence;
		m_vFree = position;
		m_fFreeTime = 0;
		m_fTime = 0;
		m_fPath = 0;
		m_fBurnout = params.m_fThrustStart + params.m_fThrustTime;

		// The engine mixes up the axes here: it uses the small inertia for turns around the world's
		// north-south axis, so rockets fired east or west swing much faster than those fired north or south
		float length = params.m_fLength + INERTIA_MARGIN;
		m_fSlowTurn = params.m_fAlignTorque * 12 / (params.m_fMass * length * length);
		m_fFastTurn = params.m_fAlignTorque / MIN_INERTIA;
	}

	//------------------------------------------------------------------------------------------------
	protected void FindImpact(notnull RIS_Obstacles obstacles, notnull RIS_FlightResult result, float level)
	{
		result.m_bHit = false;
		bool levelPassed;
		float height = obstacles.GetHeight(m_vPosition);
		while (m_fTime < m_Params.m_fTimeToLive)
		{
			Step();
			if (!levelPassed && m_vPosition[1] < level && m_vPrevious[1] >= level)
			{
				levelPassed = true;
				result.m_vLevel = vector.Lerp(m_vPrevious, m_vPosition, (m_vPrevious[1] - level) / (m_vPrevious[1] - m_vPosition[1]));
			}

			float previousHeight = height;
			height = obstacles.GetHeight(m_vPosition);
			if (height > 0 && m_fTime < m_fFreeTime + LOOK_STEP)
				continue;

			// Find where inside the last step the track met the ground
			float part = 1;
			if (height <= 0 && previousHeight - height > 0.001)
				part = Math.Clamp(previousHeight / (previousHeight - height), 0, 1);

			vector from = m_vFree;
			float fromTime = m_fFreeTime;
			float free = Look(obstacles, vector.Lerp(m_vPrevious, m_vPosition, part), m_fTime - m_fStep + m_fStep * part);
			if (height > 0 && free >= 1)
				continue;

			result.m_vImpact = vector.Lerp(from, m_vFree, free);
			result.m_fTime = Math.Lerp(fromTime, m_fFreeTime, free);
			result.m_bHit = true;
			if (!levelPassed || result.m_vLevel[1] < result.m_vImpact[1])
				result.m_vLevel = result.m_vImpact;

			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void FindPass(vector target, RIS_Obstacles obstacles, notnull RIS_FlightPass pass)
	{
		pass.m_bReached = false;
		pass.m_bBlocked = false;
		vector start = m_vPosition;
		vector along = target - start;
		along[1] = 0;
		float distance = along.NormalizeSize();
		float open = distance - GetNearTarget(distance);
		float lowest = Math.Min(start[1], target[1]) - LOST_HEIGHT;
		float gone;
		while (m_fTime < m_Params.m_fTimeToLive && m_vPosition[1] > lowest)
		{
			Step();
			float before = gone;
			gone = vector.Dot(m_vPosition - start, along);
			if (obstacles && !pass.m_bBlocked && before < open)
			{
				// The last look ends where the target begins
				float room = Math.Min(MOST_ROOM, Math.Min(gone * ROOM_PART, (distance - gone) * ROOM_PART_TARGET));
				if (gone >= open)
					pass.m_bBlocked = Look(obstacles, m_vPrevious, m_fTime, room) < 1;
				else if (obstacles.GetHeight(m_vPosition) < room)
					pass.m_bBlocked = true;
				else if (m_fTime >= m_fFreeTime + LOOK_STEP)
					pass.m_bBlocked = Look(obstacles, m_vPosition, m_fTime, room) < 1;
			}

			if (gone < distance)
				continue;

			float part = Math.Clamp((distance - before) / Math.Max(gone - before, 0.001), 0, 1);
			vector place = vector.Lerp(m_vPrevious, m_vPosition, part);
			pass.m_fTime = m_fTime - m_fStep + m_fStep * part;
			pass.m_fHeight = place[1] - target[1];
			pass.m_fSide = vector.Dot(place - start, Vector(along[2], 0, -along[0]));
			pass.m_bReached = true;
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Look for objects between the end of the last look and another place on the track
	//! \return part of the way that is free, 1 when nothing stands in it
	protected float Look(notnull RIS_Obstacles obstacles, vector place, float time, float room = 0)
	{
		float free = obstacles.GetFreePart(m_vFree, place, room);
		m_vFree = place;
		m_fFreeTime = time;
		return free;
	}

	//------------------------------------------------------------------------------------------------
	protected void Step()
	{
		if (m_Params.IsShell())
		{
			StepShell();
			return;
		}

		vector airflow = m_vVelocity - m_vAir;
		vector acceleration = GetAcceleration(airflow);

		// Without thrust, and with equal friction on all sides, the body direction changes nothing
		int steps = 1;
		if (m_fTime > m_fBurnout && m_Params.m_fForwardFriction == m_Params.m_fSideFriction)
			steps = COAST_STEPS;

		m_fStep = ENGINE_STEP * steps;
		if (steps == 1)
		{
			vector moment = Cross(m_vBody, airflow);
			float strength = GetTurnStrength(airflow.Length(), moment.Length()) * m_fStep;
			m_vBody = (m_vBody + Cross(m_vTurn, m_vBody) * m_fStep).Normalized();
			m_vTurn = m_vTurn + Vector(moment[0] * m_fSlowTurn, moment[1] * m_fSlowTurn, moment[2] * m_fFastTurn) * strength;
		}

		// Same result as the engine's own short steps, which move the rocket before changing its speed
		m_vPrevious = m_vPosition;
		m_vPosition = m_vPosition + m_vVelocity * m_fStep + acceleration * (m_fStep * m_fStep * 0.5 * (1 - 1.0 / steps));
		m_vVelocity = m_vVelocity + acceleration * m_fStep;
		m_fPath += vector.Distance(m_vPrevious, m_vPosition);
		m_fTime += m_fStep;
	}

	//------------------------------------------------------------------------------------------------
	//! For shells the engine adds gravity first and then the drag, and moves them with the average of
	//! the old and the new speed
	protected void StepShell()
	{
		m_fStep = ENGINE_STEP;
		vector falling = m_vVelocity - vector.Up * (GRAVITY * m_fStep);
		vector airflow = falling - m_vAir;
		vector velocity = falling - airflow * (m_Params.m_fShellDrag * airflow.Length() * m_fStep);
		m_vPrevious = m_vPosition;
		m_vPosition = m_vPosition + (m_vVelocity + velocity) * (m_fStep * 0.5);
		m_vVelocity = velocity;
		m_fTime += m_fStep;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] airflow velocity of the rocket relative to the air
	protected vector GetAcceleration(vector airflow)
	{
		vector acceleration = vector.Zero;
		float speed = airflow.Length();
		if (speed > 0.1)
		{
			float drag = GetDrag(speed) / speed / m_Params.m_fMass;
			vector along = m_vBody * vector.Dot(airflow, m_vBody);
			acceleration = (along * m_Params.m_fForwardFriction + (airflow - along) * m_Params.m_fSideFriction) * -drag;
		}

		if (m_fPath >= m_Params.m_fGravityDistance)
			acceleration[1] = acceleration[1] - GRAVITY;

		if (m_fTime > m_Params.m_fThrustStart - 0.001)
		{
			float thrust = Math.Clamp((m_fBurnout - m_fTime) / (m_Params.m_fThrustTime * FADE_PART), 0, 1);
			acceleration = acceleration + m_vBody * (thrust * m_Params.m_fThrustForce / m_Params.m_fMass);
		}

		return acceleration;
	}

	//------------------------------------------------------------------------------------------------
	//! Air drag of the engine for friction 1 and mass 1, the same curve for every rocket
	protected static float GetDrag(float speed)
	{
		float drag = 2 * speed + 0.012 * speed * speed;
		if (speed <= 420)
			return drag;
		if (speed < 450)
			return drag + (speed - 420) * 11.667;
		if (speed < 560)
			return drag + 350 + (speed - 450) * 24.636;
		if (speed < 665)
			return drag + 3060 + (speed - 560) * 47.381;
		if (speed < 750)
			return drag + 8035 + (speed - 665) * 75.212;

		return drag + 14428 + (speed - 750) * 132.882;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] speed speed of the air along the whole rocket
	//! \param[in] sideSpeed part of it that blows from the side
	protected static float GetTurnStrength(float speed, float sideSpeed)
	{
		float strength = TURN_BASE + speed * TURN_PER_SPEED + sideSpeed * TURN_PER_SIDE_SPEED;
		if (speed <= TURN_FAST_SPEED)
			return strength;

		float growth = 1 + (speed - TURN_FAST_SPEED) * TURN_FAST_GROWTH;
		return strength * growth * growth;
	}

	//------------------------------------------------------------------------------------------------
	protected static vector Cross(vector a, vector b)
	{
		return Vector(a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]);
	}

	//------------------------------------------------------------------------------------------------
	//! \return velocity of the air, the wind blows towards its direction angle
	static vector GetWind()
	{
		ChimeraWorld world = GetGame().GetWorld();
		if (!world)
			return vector.Zero;

		TimeAndWeatherManagerEntity weather = world.GetTimeAndWeatherManager();
		if (!weather)
			return vector.Zero;

		float angle = weather.GetWindDirection() * Math.DEG2RAD;
		return Vector(Math.Sin(angle), 0, Math.Cos(angle)) * weather.GetWindSpeed();
	}
}
