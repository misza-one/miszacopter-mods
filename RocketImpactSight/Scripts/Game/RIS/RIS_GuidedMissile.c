//! The guided missile that a gunner has selected, if it flies along the line of sight like the 9M120 Ataka.
class RIS_GuidedMissile
{
	protected static const string SEEKER = "WCS_Armament_BeamRidingSeekerComponent";

	//! The missile steers to a place on the line of sight this far ahead of itself: metres in its settings, and metres
	//! more for one that reacts slowly
	protected static const string AHEAD = "m_fTargetLeadMeters";
	protected static const string SENSITIVITY = "m_fSensitivity";
	protected static const float SLOW_AHEAD = 400;

	//! WCS leads by itself since version 9.1: its seeker then has a member for how fast the line of sight turns. What is
	//! still missing are these seconds, measured with the 9M120 and the 9M127.
	protected static const string TURNING = "m_vGuidanceAimRate";
	protected static const float LATE_LED = 0.08;

	//! Metres per second near the target
	protected static const float SPEED = 480;

	//! Metres in a second on the whole way, the slowest of them
	protected static const float SLOWEST = 330;

	//! Metres: closer it does not find the line of sight in time, and it is not fired farther. The 9M127 Vikhr reaches
	//! farther than the others, like the real one.
	protected static const float NEAREST = 600;
	protected static const float FARTHEST = 6000;
	protected static const float FARTHEST_VIKHR = 8000;
	protected static const string VIKHR = "9M127";

	//! Seconds that missiles of a type are late, by their prefab, below zero when it is no such missile
	protected static ref map<ResourceName, float> s_mLate = new map<ResourceName, float>();

	//! Seconds that it flies behind a line of sight that moves
	float m_fLate;

	protected ref RIS_WcsLink m_Weapons = new RIS_WcsLink();
	protected ref RIS_SightState m_State = new RIS_SightState();
	protected ResourceName m_sLast;
	protected int m_iLast;
	protected float m_fArrives;

	//------------------------------------------------------------------------------------------------
	void RIS_GuidedMissile(notnull IEntity turret)
	{
		m_Weapons.Scan(turret);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame
	//! \param[in] range metres to the target
	//! \param[in] now world time in seconds
	//! \return true when such missiles are selected, and while the last one still flies
	bool Update(float range, float now)
	{
		m_Weapons.ReadSelection(m_State);
		bool isFired = m_State.m_sProjectile == m_sLast && m_State.m_iRounds < m_iLast;
		m_sLast = m_State.m_sProjectile;
		m_iLast = m_State.m_iRounds;
		float late = GetLate(m_State.m_sProjectile);
		if (late < 0)
			return now < m_fArrives && m_fArrives < now + FARTHEST_VIKHR / SLOWEST;

		m_fLate = late;
		if (isFired)
			m_fArrives = now + Math.Clamp(range, NEAREST, FARTHEST_VIKHR) / SLOWEST;

		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return false when the gunner has selected something else, also while the last missile still flies
	bool IsSelected()
	{
		return GetLate(m_sLast) >= 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what the gunner has selected, without the guns
	RIS_SightState ReadSelection()
	{
		m_Weapons.ReadSelection(m_State);
		return m_State;
	}

	//------------------------------------------------------------------------------------------------
	//! \return how many are left
	int GetRounds()
	{
		return m_iLast;
	}

	//------------------------------------------------------------------------------------------------
	//! \return what fires them
	GenericComponent GetLoadout()
	{
		return m_Weapons.GetLoadout();
	}

	//------------------------------------------------------------------------------------------------
	bool IsInReach(float range)
	{
		float farthest = FARTHEST;
		if (m_sLast.Contains(VIKHR))
			farthest = FARTHEST_VIKHR;

		return m_State.m_iRounds > 0 && range > NEAREST && range < farthest;
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetLate(ResourceName prefab)
	{
		float late = -1;
		if (prefab.IsEmpty() || s_mLate.Find(prefab, late))
			return late;

		late = -1;
		Resource resource = Resource.Load(prefab);
		if (resource && resource.IsValid())
		{
			IEntityComponentSource seeker = SCR_BaseContainerTools.FindComponentSource(resource, SEEKER);
			float ahead, sensitivity;
			bool isOn;
			if (seeker && seeker.Get("Enabled", isOn) && isOn && seeker.Get(AHEAD, ahead) && seeker.Get(SENSITIVITY, sensitivity))
			{
				typename type = SEEKER.ToType();
				if (type && RIS_WcsLink.FindField(type, TURNING) >= 0)
					late = LATE_LED;
				else
					late = (ahead + SLOW_AHEAD * (1 - Math.Clamp(sensitivity, 0, 1))) / SPEED;
			}
		}

		s_mLate.Insert(prefab, late);
		return late;
	}
}
