//! The warnings of the AH-64D: a voice and no tone before it. The user chose the short words of two warners, the one for radars
//! ("Radar tracking", "Radar launch") and the one for missiles ("Missile, missile"). That the hour follows is known of the
//! first one, for the second it is a guess (docs/claude/ah-64.md).
//! An hour is narrower than a direction of the warner of WCS. It is only told when the place of the launch is known, or when
//! that direction is straight to one side.
class RIS_Ah64Voice : RIS_VoiceAlarm
{
	protected static const ResourceName TRACKING = "{6469A303B93E0A01}Sounds/RIS_ApacheTracking.wav";
	protected static const ResourceName LAUNCH = "{6469A303B93E0A02}Sounds/RIS_ApacheLaunch.wav";
	protected static const ResourceName MISSILE = "{6469A303B93E0A03}Sounds/RIS_ApacheMissile.wav";
	protected static const string HOURS = "{6469A303B93E0A04}Sounds/RIS_ApacheClock01.wav|{6469A303B93E0A05}Sounds/RIS_ApacheClock02.wav|{6469A303B93E0A06}Sounds/RIS_ApacheClock03.wav|{6469A303B93E0A07}Sounds/RIS_ApacheClock04.wav|{6469A303B93E0A08}Sounds/RIS_ApacheClock05.wav|{6469A303B93E0A09}Sounds/RIS_ApacheClock06.wav|{6469A303B93E0A0A}Sounds/RIS_ApacheClock07.wav|{6469A303B93E0A0B}Sounds/RIS_ApacheClock08.wav|{6469A303B93E0A0C}Sounds/RIS_ApacheClock09.wav|{6469A303B93E0A0D}Sounds/RIS_ApacheClock10.wav|{6469A303B93E0A0E}Sounds/RIS_ApacheClock11.wav|{6469A303B93E0A0F}Sounds/RIS_ApacheClock12.wav";
	protected static ref array<string> s_aHours;

	//! Seconds each of them takes, with the pause after it
	protected static const float TRACKING_TIME = 1.25;
	protected static const float LAUNCH_TIME = 1.25;
	protected static const float MISSILE_TIME = 1.12;
	protected static const float HOUR_TIME = 0.8;

	//! Seconds after a launch in which it shows whether the missile comes here. A battery says that itself.
	protected static const float JUDGE_TIME = 0.95;

	//! Seconds without a sentence after which it tells that the helicopter has turned
	protected static const float REST = 2;

	//! Metres between two looks within which it is the same radar, and seconds after which one that was lost is told again. The page
	//! (RIS_AsePage) shows it for the same time.
	protected static const float SAME = 50;
	protected static const float GONE_TIME = 10;

	//! When the last missile was noticed, and whether a battery has fired it and that was not told yet
	protected float m_fDue;
	protected bool m_bLaunchDue;

	//! True while "Radar launch" is heard, then "Missile, missile" is next, and not the hour
	protected bool m_bLaunch;

	//! The hours that were told, from 1 to 12
	protected ref array<int> m_aSaid = {};

	//! Where the radars stand that were heard, and when each was heard the last time
	protected ref array<vector> m_aRadars = {};
	protected ref array<float> m_aHeard = {};

	//! The sound of WCS for a missile that flies elsewhere
	protected AudioHandle m_Elsewhere = AudioHandle.Invalid;

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetHours()
	{
		if (!s_aHours)
			s_aHours = RIS_Table.Split(HOURS);

		return s_aHours;
	}

	//------------------------------------------------------------------------------------------------
	override protected void AddSounds(notnull array<ResourceName> sounds)
	{
		sounds.Insert(TRACKING);
		sounds.Insert(LAUNCH);
		sounds.Insert(MISSILE);
		foreach (string hour : GetHours())
		{
			sounds.Insert(hour);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void LookForMissiles(RIS_ThreatAlarm threats, float now)
	{
		bool wasDue = m_bMissileDue;
		bool wasBattery = m_bBattery;
		super.LookForMissiles(threats, now);
		if (m_bMissileDue && !wasDue)
			m_fDue = now;

		m_bLaunchDue = m_bBattery && (m_bLaunchDue || !wasBattery);
		if (m_bAttack)
			ForgetPassed(now);
		else
			m_aSaid.Clear();
	}

	//------------------------------------------------------------------------------------------------
	//! Behind hills a radar loses the helicopter every few seconds and finds it again. That is not a new one.
	override protected void LookForRadars(RIS_ThreatAlarm threats, float now)
	{
		bool isNew;
		if (threats)
		{
			foreach (vector place : threats.GetPlaces())
			{
				isNew = Hear(place, now) || isNew;
			}
		}

		bool wasDue = m_bRadarDue;
		super.LookForRadars(threats, now);
		m_bRadarDue = m_bRadarDue && (wasDue || isNew);
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that radar was not heard in the last seconds
	protected bool Hear(vector place, float now)
	{
		for (int i = m_aRadars.Count() - 1; i >= 0; i--)
		{
			if (now - m_aHeard[i] > GONE_TIME)
			{
				m_aRadars.Remove(i);
				m_aHeard.Remove(i);
			}
			else if (vector.Distance(m_aRadars[i], place) < SAME)
			{
				m_aHeard[i] = now;
				return false;
			}
		}

		m_aRadars.Insert(place);
		m_aHeard.Insert(now);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override protected void TellMissiles(float now)
	{
		if (m_iTelling == RIS_EThreat.MISSILE && now < m_fBusy)
			return;

		if (m_bMissileDue && !m_bBattery && now < m_fDue + JUDGE_TIME)
			return;

		if (!m_Defence.IsIncoming())
		{
			// The missile of a battery always comes here, the page only looks a moment later
			if (m_bMissileDue && !m_bBattery)
				PassOn();

			return;
		}

		// While what was told is still right, another hour is another missile, and that cannot wait
		bool isUnsaid = FindUnsaid(now) > 0;
		if (m_bMissileDue || m_bHeldBack || isUnsaid && (!m_aSaid.IsEmpty() || now >= m_fBusy + REST))
			Begin(RIS_EThreat.MISSILE, now);
	}

	//------------------------------------------------------------------------------------------------
	//! A missile that flies elsewhere has no words, but the crew hears of the launch as in the other helicopters
	protected void PassOn()
	{
		m_bMissileDue = false;
		m_bHeldBack = true;
		string sound = RIS_ThreatAlarm.GetSound(m_Warner);
		if (!sound.IsEmpty())
			m_Elsewhere = m_Sounds.SoundEvent(sound);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Begin(int threat, float now)
	{
		super.Begin(threat, now);
		if (threat == RIS_EThreat.RADAR)
		{
			m_bRadarDue = false;
			m_fBusy = now + TRACKING_TIME;
			Play(TRACKING);
			return;
		}

		m_bMissileDue = false;
		m_bHeldBack = false;
		StopElsewhere();
		if (!m_bLaunchDue)
		{
			SayMissile(now);
			return;
		}

		m_bLaunchDue = false;
		m_bLaunch = true;
		m_fWord = now + LAUNCH_TIME;
		m_fBusy = m_fWord + MISSILE_TIME + HOUR_TIME;
		Play(LAUNCH);
	}

	//------------------------------------------------------------------------------------------------
	protected void SayMissile(float now)
	{
		m_bLaunch = false;
		m_fWord = now + MISSILE_TIME;
		m_fBusy = m_fWord + HOUR_TIME;
		Play(MISSILE);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Continue(RIS_ThreatAlarm threats, float now)
	{
		m_fBusy = now;
		if (!m_Defence.IsIncoming())
			return;

		if (m_bLaunch)
		{
			SayMissile(now);
			return;
		}

		int hour = FindUnsaid(now);
		if (hour > 0)
			m_aSaid.Insert(hour);
		else if (!m_aSaid.IsEmpty())
			hour = m_aSaid[m_aSaid.Count() - 1];

		if (hour <= 0)
			return;

		m_fBusy = now + HOUR_TIME;
		Play(GetHours()[hour - 1]);
	}

	//------------------------------------------------------------------------------------------------
	//! \return from where the missiles come, only those hours that are sure
	protected array<int> FindHours(float now)
	{
		array<vector> places = {};
		if (m_Crew.RIS_GetMissileWatch())
			m_Crew.RIS_GetMissileWatch().AddPlaces(now, places);

		array<int> hours = {};
		array<int> sectors = {};
		foreach (vector place : places)
		{
			int hour = Math.Round(RIS_MissileWatch.GetBearing(m_Vehicle, place) / 30);
			hour = (hour + 23) % 12 + 1;
			if (!hours.Contains(hour))
				hours.Insert(hour);

			sectors.Insert(RIS_MissileWatch.GetSector(m_Vehicle, place));
		}

		// Those that only the warner of WCS knows
		foreach (int i, int sector : m_Defence.m_aSectors)
		{
			if (!m_Defence.m_aIncoming[i] || sectors.Contains(sector) || sector % 2 != 0)
				continue;

			int straight = (sector / 2 + 3) % 4 * 3 + 3;
			if (!hours.Contains(straight))
				hours.Insert(straight);
		}

		return hours;
	}

	//------------------------------------------------------------------------------------------------
	//! \return an hour from which one comes and that was not told yet, otherwise 0
	protected int FindUnsaid(float now)
	{
		foreach (int hour : FindHours(now))
		{
			if (!IsNear(m_aSaid, hour))
				return hour;
		}

		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when one of them is that hour or the one beside it
	protected bool IsNear(notnull array<int> hours, int hour)
	{
		foreach (int other : hours)
		{
			int apart = (hour - other + 12) % 12;
			if (apart <= 1 || apart == 11)
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! When the helicopter turns, what was told before is not right any more
	protected void ForgetPassed(float now)
	{
		if (m_aSaid.IsEmpty())
			return;

		array<int> hours = FindHours(now);
		if (hours.IsEmpty())
			return;

		for (int i = m_aSaid.Count() - 1; i >= 0; i--)
		{
			if (!IsNear(hours, m_aSaid[i]))
				m_aSaid.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void StopElsewhere()
	{
		if (m_Sounds && m_Elsewhere != AudioHandle.Invalid)
			m_Sounds.Terminate(m_Elsewhere);

		m_Elsewhere = AudioHandle.Invalid;
	}

	//------------------------------------------------------------------------------------------------
	override protected void Reset()
	{
		super.Reset();
		StopElsewhere();
		m_bLaunchDue = false;
		m_bLaunch = false;
		m_aSaid.Clear();
		m_aRadars.Clear();
		m_aHeard.Clear();
	}
}
