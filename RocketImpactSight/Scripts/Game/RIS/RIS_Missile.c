//! One missile in the air that somebody else has fired, as RIS_MissileWatch has found it
class RIS_Missile : Managed
{
	//! A missile comes when it would pass nearer than that, in metres, and in metres more for each metre it is away
	protected static const float NEAR = 50;
	protected static const float NEAR_PART = 0.05;

	//! Seconds for which it counts as coming after it has turned away, because a seeker looks for its target all the time
	protected static const float COMING_TIME = 0.8;

	//! Seconds for which a launch is shown at least, and at most
	protected static const float LEAST_TIME = 4;
	protected static const float MOST_TIME = 20;

	//! Metres by which it has to be farther away again to count as passed
	protected static const float PASSED = 100;

	IEntity m_Entity;

	//! Where it was when it was seen first, so nearly the place it was fired from
	vector m_vStart;

	protected float m_fStart;
	protected float m_fComing = -COMING_TIME;
	protected float m_fNearest = float.MAX;
	protected vector m_vWay;
	protected float m_fLast;

	//------------------------------------------------------------------------------------------------
	//! \param[in] start where it was seen first
	void RIS_Missile(notnull IEntity entity, vector start, notnull IEntity vehicle, float now)
	{
		m_Entity = entity;
		m_vStart = start;
		m_fStart = now;
		m_vWay = entity.GetOrigin() - vehicle.GetOrigin();
		m_fLast = now;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when there is nothing to tell of it any more
	bool Update(notnull IEntity vehicle, float now)
	{
		float age = now - m_fStart;
		if (!m_Entity || m_Entity.IsDeleted())
			return age < LEAST_TIME;

		// Seen from the helicopter, so its own speed is in it
		vector way = m_Entity.GetOrigin() - vehicle.GetOrigin();
		vector moved = way - m_vWay;
		float distance = way.Length();
		m_fNearest = Math.Min(m_fNearest, distance);
		if (now > m_fLast && moved.LengthSq() > 0.01)
		{
			vector course = moved.Normalized();
			float ahead = -vector.Dot(way, course);
			float beside = (way + course * ahead).Length();
			if (ahead > 0 && beside < NEAR + distance * NEAR_PART)
				m_fComing = now;

			m_vWay = way;
			m_fLast = now;
		}

		return age < LEAST_TIME || (age < MOST_TIME && distance < m_fNearest + PASSED);
	}

	//------------------------------------------------------------------------------------------------
	bool IsComing(float now)
	{
		return m_Entity && !m_Entity.IsDeleted() && now - m_fComing < COMING_TIME;
	}
}
