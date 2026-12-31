//! What the helicopter does, for the instruments of a head-up display.
class RIS_FlightData
{
	protected static const float KMH = 3.6;
	protected static const float GRAVITY = 9.81;

	//! Seconds over which the load is averaged
	protected static const float LOAD_AVERAGE = 0.3;

	//! Degrees
	float m_fHeading;
	float m_fPitch;

	//! Degrees, positive to the right
	float m_fBank;

	//! Kilometres per hour, negative when it flies backwards
	float m_fGroundSpeed;
	float m_fAirSpeed;

	//! The same through the air to any side, without climb and descent
	float m_fLevelSpeed;

	//! Degrees from the nose to where it moves through the air, positive to the right. Means nothing while it is slow.
	float m_fSlip;

	//! Metres above the ground, and above the sea
	float m_fHeight;
	float m_fAltitude;

	//! Metres per second
	float m_fClimb;

	//! Weight on the rotor, 1 in level flight
	float m_fLoad = 1;

	//! Kilometres per hour over the ground: to the right, and ahead
	float m_fRight;
	float m_fAhead;

	//! Metres to where the automatic hover began: to the right, and ahead
	float m_fHoverRight;
	float m_fHoverAhead;

	protected vector m_vHover;
	protected bool m_bHovers;
	protected vector m_vVelocity;
	protected float m_fTime;

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame
	//! \param[in] hovers true while the automatic hover is on
	//! \param[in] now world time in seconds
	void Update(notnull IEntity vehicle, bool hovers, float now)
	{
		vector place[4];
		vehicle.GetWorldTransform(place);
		vector nose = place[2];
		vector flat = Vector(nose[0], 0, nose[2]).Normalized();
		vector side = Vector(flat[2], 0, -flat[0]);
		m_fHeading = Math.Repeat(Math.Atan2(nose[0], nose[2]) * Math.RAD2DEG, 360);
		m_fPitch = Math.Asin(Math.Clamp(nose[1], -1, 1)) * Math.RAD2DEG;
		m_fBank = Math.Atan2(-place[0][1], place[1][1]) * Math.RAD2DEG;
		m_fAltitude = place[3][1];
		m_fHeight = Math.Max(place[3][1] - RIS_Obstacles.GetGround(vehicle.GetWorld(), place[3]), 0);

		if (hovers && !m_bHovers)
			m_vHover = place[3];

		m_bHovers = hovers;
		vector way = m_vHover - place[3];
		m_fHoverRight = vector.Dot(way, side);
		m_fHoverAhead = vector.Dot(way, flat);

		Physics physics = vehicle.GetPhysics();
		if (!physics)
			return;

		vector velocity = physics.GetVelocity();
		m_fClimb = velocity[1];
		m_fRight = vector.Dot(velocity, side) * KMH;
		m_fAhead = vector.Dot(velocity, flat) * KMH;
		m_fGroundSpeed = Math.Sqrt(m_fRight * m_fRight + m_fAhead * m_fAhead);
		if (m_fAhead < 0)
			m_fGroundSpeed = -m_fGroundSpeed;

		vector air = velocity - RIS_RocketSimulator.GetWind();
		m_fAirSpeed = vector.Dot(air, nose) * KMH;
		air[1] = 0;
		m_fLevelSpeed = air.Length() * KMH;
		m_fSlip = Math.Atan2(vector.Dot(air, side), vector.Dot(air, flat)) * Math.RAD2DEG;

		float passed = now - m_fTime;
		m_fTime = now;
		if (passed > 0 && passed < 1)
		{
			vector push = (velocity - m_vVelocity) / passed + vector.Up * GRAVITY;
			m_fLoad = Math.Lerp(m_fLoad, vector.Dot(push, place[1]) / GRAVITY, Math.Clamp(passed / LOAD_AVERAGE, 0, 1));
		}

		m_vVelocity = velocity;
	}
}
