//! Remembers what the radar has lost, or what it had found when it was switched off. The radar and the map show it, nothing
//! else does. The crew can go through these places like through the targets of the radar and turn a camera there.
//! That is an addition, nobody has told what the real helicopter does with such targets.
class RIS_RadarMemory : Managed
{
	//! Seconds after which something without a mark is forgotten, and how much of it there can be
	protected static const float KEEP_TIME = 600;
	protected static const int MOST = 20;

	//! Metres between a target and the place at which it was remembered, because the games of the crew are not equally far
	protected static const float NEAR_PLACE = 30;

	//! Seconds without a look at a place after which the radar comes back to it. Before that it has only watched how
	//! something went into hiding there, and that is worth remembering.
	protected static const float LEAVE_TIME = 14;

	protected ref array<ref RIS_RadarTrace> m_aTraces = {};
	protected float m_fNow;

	//------------------------------------------------------------------------------------------------
	array<ref RIS_RadarTrace> GetTraces()
	{
		return m_aTraces;
	}

	//------------------------------------------------------------------------------------------------
	bool IsEmpty()
	{
		return m_aTraces.IsEmpty();
	}

	//------------------------------------------------------------------------------------------------
	void Clear()
	{
		m_aTraces.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Only what the crew has marked stays
	void ClearUnmarked()
	{
		for (int i = m_aTraces.Count() - 1; i >= 0; i--)
		{
			if (m_aTraces[i].m_eMark == RIS_EMark.NONE)
				m_aTraces.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return seconds since the radar has seen it
	float GetAge(notnull RIS_RadarTrace trace)
	{
		return m_fNow - trace.m_fSeen;
	}

	//------------------------------------------------------------------------------------------------
	//! \return whole minutes since the radar has seen it
	int GetMinutes(notnull RIS_RadarTrace trace)
	{
		return Math.Floor(GetAge(trace) / 60);
	}

	//------------------------------------------------------------------------------------------------
	//! \return the trace nearest to that place, null when there is none
	RIS_RadarTrace FindAt(vector place)
	{
		RIS_RadarTrace nearest;
		float least = NEAR_PLACE;
		foreach (RIS_RadarTrace trace : m_aTraces)
		{
			float away = vector.DistanceXZ(place, trace.m_vPosition);
			if (away >= least)
				continue;

			least = away;
			nearest = trace;
		}

		return nearest;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] contact what the radar does not see any more
	//! \param[in] now world time in seconds
	//! \param[in] time time of the radar in seconds
	//! \return its trace
	RIS_RadarTrace Keep(notnull RIS_RadarContact contact, float now, float time)
	{
		if (m_aTraces.Count() >= MOST)
			DropOldest();

		RIS_RadarTrace trace = new RIS_RadarTrace(contact, time - contact.m_fSeen, now, time);
		m_aTraces.Insert(trace);
		return trace;
	}

	//------------------------------------------------------------------------------------------------
	//! The first one is always the oldest, and those with a mark stay as long as there are others
	protected void DropOldest()
	{
		foreach (int i, RIS_RadarTrace trace : m_aTraces)
		{
			if (trace.m_eMark != RIS_EMark.NONE)
				continue;

			m_aTraces.RemoveOrdered(i);
			return;
		}

		m_aTraces.RemoveOrdered(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame
	//! \param[in] contacts what the radar sees
	//! \param[in] now world time in seconds
	//! \param[in] time time of the radar in seconds
	void Update(notnull array<ref RIS_RadarContact> contacts, float now, float time)
	{
		m_fNow = now;
		for (int i = m_aTraces.Count() - 1; i >= 0; i--)
		{
			RIS_RadarTrace trace = m_aTraces[i];
			if (time - trace.m_fLooked > LEAVE_TIME)
				trace.m_bLeft = true;

			bool isOld = trace.m_eMark == RIS_EMark.NONE && now - trace.m_fSeen > KEEP_TIME;
			bool isGone = isOld || trace.m_Entity && RIS_Radar.IsDestroyed(trace.m_Entity);
			foreach (RIS_RadarContact contact : contacts)
			{
				isGone = isGone || trace.IsSame(contact);
			}

			if (isGone)
				m_aTraces.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The radar can look at this place and has not found anything there. It stays the last thing that is known of the vehicle.
	//! \param[in] time time of the radar in seconds
	void Miss(notnull RIS_RadarTrace trace, float time)
	{
		trace.m_fLooked = time;
		trace.m_bEmpty = trace.m_bLeft;
	}
}
