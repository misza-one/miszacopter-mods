//! A vehicle or helicopter that the radar has found.
class RIS_RadarContact : Managed
{
	//! Seconds between two looks at which the way it has moved tells its speed
	protected static const float SPEED_TIME = 0.2;

	//! Metres per second, a contact that is faster has been put to another place
	protected static const float MAX_SPEED = 150;

	IEntity m_Entity;
	RplId m_Id;
	bool m_bIsHelicopter;

	//! Where it was when the radar saw it last, how fast it moved, and when that was
	vector m_vPosition;
	vector m_vVelocity;
	float m_fSeen;

	//------------------------------------------------------------------------------------------------
	void RIS_RadarContact(notnull IEntity entity, vector position, float time)
	{
		m_Entity = entity;
		m_Id = Replication.FindItemId(entity);
		m_bIsHelicopter = entity.FindComponent(SCR_HelicopterControllerComponent) != null;
		m_vPosition = position;
		m_fSeen = time;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] time time of the radar in seconds
	void See(vector position, float time)
	{
		float passed = time - m_fSeen;
		if (passed < SPEED_TIME)
			return;

		m_vVelocity = (position - m_vPosition) / passed;
		if (m_vVelocity.Length() > MAX_SPEED)
			m_vVelocity = vector.Zero;

		m_vPosition = position;
		m_fSeen = time;
	}

	//------------------------------------------------------------------------------------------------
	//! \return where it should be now if it has gone on like before
	vector Guess(float time)
	{
		return m_vPosition + m_vVelocity * (time - m_fSeen);
	}
}
