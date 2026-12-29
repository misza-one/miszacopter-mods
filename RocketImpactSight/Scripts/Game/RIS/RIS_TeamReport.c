//! Tells the server what the crew has seen of the vehicles it has marked, for the paper maps of its side. Only a look at one
//! counts, and what the radar remembers has the age it has.
class RIS_TeamReport
{
	//! Seconds between two reports, and how much newer a look has to be to count
	protected static const float INTERVAL = 4;

	//! The same after a mark was given, and for how long: the server needs a moment until the crew has it
	protected static const float SHORT_INTERVAL = 0.5;
	protected static const float HURRY_TIME = 2;
	protected static const float NEWER = 1;

	//! Vehicles that were told, and the world time in seconds of the look at each
	protected ref array<RplId> m_aTold = {};
	protected ref array<float> m_aSeen = {};
	protected float m_fNext;
	protected bool m_bHurries;
	protected float m_fHurried;

	//! Destroyed ones the server knows of
	protected ref array<RplId> m_aWrecks = {};

	//------------------------------------------------------------------------------------------------
	//! Has to be called in every frame in which the radar works for the player
	//! \param[in] now world time in seconds
	//! \param[in] time time of the radar in seconds
	void Update(notnull RIS_Radar radar, notnull SCR_HelicopterControllerComponent crew, notnull array<ref RIS_RadarContact> contacts, float now, float time)
	{
		if (m_bHurries)
		{
			m_bHurries = false;
			m_fHurried = now;
			m_fNext = now;
		}

		if (now < m_fNext && m_fNext < now + INTERVAL * 2)
			return;

		m_fNext = now + INTERVAL;
		if (now - m_fHurried < HURRY_TIME)
			m_fNext = now + SHORT_INTERVAL;

		if (!crew.RIS_IsSharing())
		{
			m_aTold.Clear();
			m_aSeen.Clear();
			return;
		}

		array<RplId> vehicles = {};
		array<vector> places = {};
		array<float> ages = {};
		array<RplId> wrecks = {};
		foreach (RplId marked : crew.RIS_GetMarked())
		{
			IEntity entity = IEntity.Cast(Replication.FindItem(marked));
			if (entity && RIS_Radar.IsDestroyed(entity))
			{
				if (!m_aWrecks.Contains(marked) && radar.IsLookedAt(entity))
				{
					m_aWrecks.Insert(marked);
					wrecks.Insert(marked);
				}

				continue;
			}

			vector place;
			float age;
			if (!FindLook(radar, marked, contacts, time, place, age) || !IsNewer(marked, now - age))
				continue;

			vehicles.Insert(marked);
			places.Insert(place);
			ages.Insert(age);
		}

		if (!vehicles.IsEmpty() || !wrecks.IsEmpty())
			crew.RIS_TellTeam(vehicles, places, ages, wrecks);
	}

	//------------------------------------------------------------------------------------------------
	//! \param[out] place where the crew has seen it last
	//! \param[out] age seconds since then
	//! \return false when this player knows nothing of it
	protected bool FindLook(notnull RIS_Radar radar, RplId vehicle, notnull array<ref RIS_RadarContact> contacts, float time, out vector place, out float age)
	{
		foreach (RIS_RadarContact contact : contacts)
		{
			if (contact.m_Id != vehicle)
				continue;

			place = contact.m_vPosition;
			age = Math.Max(time - contact.m_fSeen, 0);
			return true;
		}

		foreach (RIS_RadarTrace trace : radar.GetMemory().GetTraces())
		{
			if (trace.m_Id != vehicle)
				continue;

			place = trace.m_vPosition;
			age = Math.Max(radar.GetMemory().GetAge(trace), 0);
			return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] seen world time in seconds of the look
	//! \return true when the server has not heard of it, and remembers that it does now
	protected bool IsNewer(RplId vehicle, float seen)
	{
		int number = m_aTold.Find(vehicle);
		if (number < 0)
		{
			m_aTold.Insert(vehicle);
			m_aSeen.Insert(seen);
			return true;
		}

		if (seen - m_aSeen[number] < NEWER)
			return false;

		m_aSeen[number] = seen;
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! The next look at that vehicle counts again, whatever was told before
	void Forget(RplId vehicle)
	{
		int number = m_aTold.Find(vehicle);
		if (number < 0)
			return;

		m_aTold.Remove(number);
		m_aSeen.Remove(number);
	}

	//------------------------------------------------------------------------------------------------
	//! The next reports come at once
	void Hurry()
	{
		m_bHurries = true;
	}
}
