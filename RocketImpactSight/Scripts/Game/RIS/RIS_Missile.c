//! One missile in the air that somebody else has fired, as RIS_MissileWatch has found it
class RIS_Missile : Managed
{
	//! A missile comes when it would pass nearer than that, in metres, and in metres more for each metre it is away
	protected static const float NEAR = 50;
	protected static const float NEAR_PART = 0.05;

	//! The same part in the first seconds, 25 degrees to each side. A Stinger that came nearer than 60 m in the end would have
	//! passed at 240 m for the first two seconds, because it flies ahead of its target at first. A warning cannot wait that long.
	protected static const float YOUNG_TIME = 4;
	protected static const float YOUNG_PART = 0.45;

	//! In that time it also counts when its own course over the ground leads to the helicopter within 30 degrees. It leaves the
	//! tube slower than a fast helicopter flies, and by the movement between the two alone it would pass kilometres away.
	protected static const float YOUNG_COURSE = 0.87;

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
	protected bool m_bJudged;
	protected float m_fNearest = float.MAX;
	protected vector m_vWay;
	protected vector m_vPlace;
	protected float m_fLast;

	//------------------------------------------------------------------------------------------------
	//! \param[in] start where it was seen first
	void RIS_Missile(notnull IEntity entity, vector start, notnull IEntity vehicle, float now)
	{
		m_Entity = entity;
		m_vStart = start;
		m_fStart = now;
		m_vPlace = entity.GetOrigin();
		m_vWay = m_vPlace - vehicle.GetOrigin();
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
		vector place = m_Entity.GetOrigin();
		vector way = place - vehicle.GetOrigin();
		vector moved = way - m_vWay;
		float distance = way.Length();
		m_fNearest = Math.Min(m_fNearest, distance);
		if (now > m_fLast && moved.LengthSq() > 0.01)
		{
			vector course = moved.Normalized();
			float ahead = -vector.Dot(way, course);
			float beside = (way + course * ahead).Length();
			float part = NEAR_PART;
			if (age < YOUNG_TIME)
				part = YOUNG_PART;

			if (ahead > 0 && beside < NEAR + distance * part)
				m_fComing = now;
			else if (age < YOUNG_TIME && -vector.Dot(way.Normalized(), (place - m_vPlace).Normalized()) > YOUNG_COURSE)
				m_fComing = now;

			m_vWay = way;
			m_vPlace = place;
			m_fLast = now;
			m_bJudged = true;
		}

		return age < LEAST_TIME || (age < MOST_TIME && distance < m_fNearest + PASSED);
	}

	//------------------------------------------------------------------------------------------------
	//! \return false until it was seen to move
	bool IsJudged()
	{
		return m_bJudged;
	}

	//------------------------------------------------------------------------------------------------
	bool IsComing(float now)
	{
		return m_Entity && !m_Entity.IsDeleted() && now - m_fComing < COMING_TIME;
	}
}
