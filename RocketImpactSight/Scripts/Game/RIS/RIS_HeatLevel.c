//! How warm the sun makes the ground, for pictures of heat with a fixed range of temperatures: 0 at night, 1 by day without sun, 2 in
//! full sun. It changes by itself with the hour and the clouds, and never at once, as the level of a real camera does.
class RIS_HeatLevel
{
	//! The most it changes in a second when the weather changes at once
	protected static const float SPEED = 0.67;

	//! Seconds between two looks at the sky, and after which a picture that nobody saw begins with the right level
	protected static const float LOOK_INTERVAL = 1;
	protected static const float LONG_GONE = 0.5;

	protected float m_fLevel;
	protected float m_fGoal;
	protected float m_fNextLook;
	protected float m_fSeen = -LONG_GONE - 1;

	//! The most the sun counts under clouds with gaps
	protected float m_fGaps;

	//------------------------------------------------------------------------------------------------
	//! \param[in] gaps the most the sun counts under clouds with gaps, for a scale that shows the shadow of a cloud and the sun beside it
	void RIS_HeatLevel(float gaps = 1)
	{
		m_fGaps = gaps;
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the picture is on a screen
	//! \param[in] now world time in seconds
	float Get(notnull IEntity vehicle, float now)
	{
		if (now >= m_fNextLook)
		{
			m_fNextLook = now + LOOK_INTERVAL;
			m_fGoal = RIS_Daylight.Get(vehicle.GetWorld()) + RIS_Daylight.GetSun(vehicle.GetWorld(), vehicle.GetOrigin(), m_fGaps);
		}

		float most = SPEED * (now - m_fSeen);
		if (now > m_fSeen + LONG_GONE)
			m_fLevel = m_fGoal;
		else
			m_fLevel += Math.Clamp(m_fGoal - m_fLevel, -most, most);

		m_fSeen = now;
		return m_fLevel;
	}
}
