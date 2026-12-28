//! How fast a target drives or flies, from the places where it was seen. The server does not send the speed of
//! everything, but it does send the places.
class RIS_TargetMotion
{
	//! Seconds between two looks at the place of the target, and seconds that the speed is an average of
	protected static const float INTERVAL = 0.1;
	protected static const float AVERAGE = 0.5;

	//! Seconds without a look after which the speed is forgotten
	protected static const float LOST = 1;

	//! Metres a second, more than that is a jump and no speed
	protected static const float MAX_SPEED = 120;

	vector m_vVelocity;

	protected vector m_vSeen;
	protected float m_fSeen;

	//------------------------------------------------------------------------------------------------
	//! \param[in] isSame false when this is another target than the last time
	//! \param[in] now world time in seconds
	void Update(vector position, bool isSame, float now)
	{
		// Between two frames the way of the target and the time do not fit together well enough
		float passed = now - m_fSeen;
		if (isSame && passed >= 0 && passed < INTERVAL)
			return;

		vector velocity = (position - m_vSeen) / Math.Max(passed, INTERVAL);
		if (!isSame || passed < 0 || passed > LOST || velocity.Length() > MAX_SPEED)
			m_vVelocity = vector.Zero;
		else
			m_vVelocity = vector.Lerp(m_vVelocity, velocity, Math.Clamp(passed / AVERAGE, 0, 1));

		m_vSeen = position;
		m_fSeen = now;
	}
}
