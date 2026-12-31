//! What the voice of the Ka-52 can add to its warning. The first four are also numbers of quarters, clockwise.
enum RIS_EVoiceWord
{
	AHEAD,
	RIGHT,
	BEHIND,
	LEFT,
	UNKNOWN
}

//! The warnings of the Ka-52 by tone and voice, instead of the one sound WCS has for everything. In a recording of a real one
//! a tone of 942 Hz lasts 0.54 seconds, and 0.95 seconds after its beginning a woman says "Атака" and from where. That
//! is what a missile gets here. No recording tells how the real one warns of a radar, so that tone and "Облучение" are an
//! addition, and so is the tone that goes on while the missile comes.
//! In the recording the voice calls a missile "Стингер" after the direction. The other three names are an addition.
class RIS_Ka52Voice : RIS_VoiceAlarm
{
	protected static const ResourceName MISSILE_TONE = "{6469A303B934B020}Sounds/RIS_MissileTone.wav";
	protected static const ResourceName RADAR_TONE = "{6469A303B934B021}Sounds/RIS_RadarTone.wav";

	// In the order of RIS_EVoiceWord
	protected static const ref array<ResourceName> MISSILE_WORDS = {
		"{6469A303B934B022}Sounds/RIS_MissileAhead.wav", "{6469A303B934B023}Sounds/RIS_MissileRight.wav",
		"{6469A303B934B024}Sounds/RIS_MissileBehind.wav", "{6469A303B934B025}Sounds/RIS_MissileLeft.wav",
		"{6469A303B934B026}Sounds/RIS_Missile.wav"
	};
	protected static const ref array<ResourceName> RADAR_WORDS = {
		"{6469A303B934B027}Sounds/RIS_RadarAhead.wav", "{6469A303B934B028}Sounds/RIS_RadarRight.wav",
		"{6469A303B934B029}Sounds/RIS_RadarBehind.wav", "{6469A303B934B02A}Sounds/RIS_RadarLeft.wav",
		"{6469A303B934B02B}Sounds/RIS_Radar.wav"
	};

	//! What the voice calls a missile, how long that takes, and what is in the names the game has for it: of the files of
	//! WCS and others, or what a battery says of itself. The last list has the number of the sound for each of those.
	protected static const ref array<ResourceName> KINDS = {
		"{6469A303B934B02C}Sounds/RIS_KindStinger.wav", "{6469A303B934B02D}Sounds/RIS_KindIgla.wav",
		"{6469A303B934B02E}Sounds/RIS_KindS125.wav", "{6469A303B934B02F}Sounds/RIS_KindHawk.wav"
	};
	protected static const string KIND_TIMES = "0.9|0.75|1.85|0.75";
	protected static ref array<float> s_aKindTimes;
	protected static const string KIND_NAMES = "FIM92|AIM92|9K39|9M313|C-125|XOK";
	protected static ref array<string> s_aKindNames;
	protected static const string KIND_NUMBERS = "0|0|1|1|2|3";
	protected static ref array<int> s_aKindNumbers;

	//! Seconds from the beginning of a tone to the words, and those the words take at most
	protected static const float MISSILE_WORD = 0.95;
	protected static const float MISSILE_TIME = 1.35;
	protected static const float RADAR_WORD = 0.7;
	protected static const float RADAR_TIME = 1.65;

	//! Seconds between two tones while a missile comes, those without a sentence after which it tells that the helicopter has
	//! turned, and those after a sentence in which another direction follows without a tone
	protected static const float TONE_STEP = 1.2;
	protected static const float REST = 2;
	protected static const float FOLLOWS = 0.3;

	//! The direction that was told last, and when the kind of that missile follows, below zero when it does not
	protected int m_iWord = RIS_EVoiceWord.UNKNOWN;
	protected float m_fKind = -1;
	protected float m_fTone;

	//! Where those missiles are that were told
	protected ref array<int> m_aSaid = {};

	//------------------------------------------------------------------------------------------------
	protected static array<string> GetKindNames()
	{
		if (!s_aKindNames)
			s_aKindNames = RIS_Table.Split(KIND_NAMES);

		return s_aKindNames;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<int> GetKindNumbers()
	{
		if (!s_aKindNumbers)
			s_aKindNumbers = RIS_Table.SplitInts(KIND_NUMBERS);

		return s_aKindNumbers;
	}

	//------------------------------------------------------------------------------------------------
	protected static array<float> GetKindTimes()
	{
		if (!s_aKindTimes)
			s_aKindTimes = RIS_Table.SplitFloats(KIND_TIMES);

		return s_aKindTimes;
	}

	//------------------------------------------------------------------------------------------------
	override protected void AddSounds(notnull array<ResourceName> sounds)
	{
		sounds.Insert(MISSILE_TONE);
		sounds.Insert(RADAR_TONE);
		sounds.InsertAll(MISSILE_WORDS);
		sounds.InsertAll(RADAR_WORDS);
		sounds.InsertAll(KINDS);
	}

	//------------------------------------------------------------------------------------------------
	override protected void LookForMissiles(RIS_ThreatAlarm threats, float now)
	{
		super.LookForMissiles(threats, now);
		if (m_bAttack)
			ForgetPassed();
		else
			m_aSaid.Clear();
	}

	//------------------------------------------------------------------------------------------------
	override protected void TellMissiles(float now)
	{
		if (m_iTelling == RIS_EThreat.MISSILE && now < m_fBusy)
			return;

		// The tone tells of every launch, the words only of a missile that comes, like the red sign on the page
		bool isComing = m_Defence.IsIncoming();
		if (m_bMissileDue && !isComing)
			Begin(RIS_EThreat.MISSILE, now);

		if (!isComing)
			return;

		if (m_bHeldBack)
		{
			m_bHeldBack = false;
			m_bMissileDue = true;
		}

		// While what was told is still right, another direction is another missile, and that cannot wait
		bool isUnsaid = FindUnsaid() != RIS_EVoiceWord.UNKNOWN;
		bool isMore = isUnsaid && !m_aSaid.IsEmpty();
		if (isMore && m_iTelling == RIS_EThreat.MISSILE && now < m_fBusy + FOLLOWS)
		{
			m_bMissileDue = false;
			m_fWord = now;
			m_fBusy = now + MISSILE_TIME;
			m_fKind = m_fBusy;
			return;
		}

		if (m_fKind >= 0)
		{
			m_fKind = -1;
			int kind = FindKind(now);
			if (kind >= 0)
			{
				m_fBusy = now + GetKindTimes()[kind];
				Play(KINDS[kind]);
				return;
			}
		}

		if (m_bMissileDue || isMore || isUnsaid && now >= m_fBusy + REST)
		{
			Begin(RIS_EThreat.MISSILE, now);
			return;
		}

		if (now < m_fTone + TONE_STEP || !m_bBattery && !m_Defence.m_aIncoming.Contains(true))
			return;

		m_fTone = now;
		Play(MISSILE_TONE);
	}

	//------------------------------------------------------------------------------------------------
	override protected void Begin(int threat, float now)
	{
		super.Begin(threat, now);
		m_fTone = now;
		if (threat == RIS_EThreat.MISSILE)
		{
			m_fWord = now + MISSILE_WORD;
			m_fBusy = m_fWord + MISSILE_TIME;

			// After a turn, when nothing of what was told is right any more, it is still the same missile
			m_fKind = -1;
			if (m_bMissileDue || !m_aSaid.IsEmpty())
				m_fKind = m_fBusy;

			m_bMissileDue = false;
			Play(MISSILE_TONE);
		}
		else
		{
			m_bRadarDue = false;
			m_fWord = now + RADAR_WORD;
			m_fBusy = m_fWord + RADAR_TIME;
			Play(RADAR_TONE);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! The words after the tone
	override protected void Continue(RIS_ThreatAlarm threats, float now)
	{
		if (m_iTelling != RIS_EThreat.MISSILE)
		{
			Play(RADAR_WORDS[ChooseRadar(threats)]);
			return;
		}

		if (!m_Defence.IsIncoming())
		{
			m_bHeldBack = true;
			m_fKind = -1;
			m_fBusy = now;
			return;
		}

		m_iWord = ChooseMissile();
		Play(MISSILE_WORDS[m_iWord]);
	}

	//------------------------------------------------------------------------------------------------
	//! \return a direction that was not told yet or, when there is none, one that is still right
	protected int ChooseMissile()
	{
		int word = FindUnsaid();
		if (word != RIS_EVoiceWord.UNKNOWN)
			m_aSaid.Insert(word);
		else if (!m_aSaid.IsEmpty() && !m_Defence.m_aSectors.IsEmpty())
			word = m_aSaid[m_aSaid.Count() - 1];

		return word;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the number of the kind of missile that comes from where the voice has told, -1 when that is not sure
	protected int FindKind(float now)
	{
		if (m_iWord == RIS_EVoiceWord.UNKNOWN || !m_Crew.RIS_GetMissileWatch())
			return -1;

		array<int> sectors = {};
		array<string> names = {};
		m_Crew.RIS_GetMissileWatch().AddNames(now, sectors, names);
		int found = -1;
		foreach (int i, int sector : sectors)
		{
			if (!IsNear(m_iWord, sector))
				continue;

			int kind = -1;
			foreach (int k, string part : GetKindNames())
			{
				if (names[i].Contains(part))
					kind = GetKindNumbers()[k];
			}

			// Two of different kinds from the same side
			if (kind < 0 || found >= 0 && kind != found)
				return -1;

			found = kind;
		}

		return found;
	}

	//------------------------------------------------------------------------------------------------
	//! \return the direction of the radar that was found last
	protected int ChooseRadar(RIS_ThreatAlarm threats)
	{
		if (!threats || !threats.IsTracked())
			return RIS_EVoiceWord.UNKNOWN;

		array<vector> places = threats.GetPlaces();
		return GetWord(RIS_MissileWatch.GetSector(m_Vehicle, places[places.Count() - 1]));
	}

	//------------------------------------------------------------------------------------------------
	//! Those straight from one side go before those between two
	//! \return a direction from which one comes and that was not told yet, otherwise UNKNOWN
	protected int FindUnsaid()
	{
		int best = RIS_EVoiceWord.UNKNOWN;
		int most;
		foreach (int i, int sector : m_Defence.m_aSectors)
		{
			if (!m_Defence.m_aIncoming[i] || IsSaid(sector))
				continue;

			int points = 1;
			if (sector % 2 == 0)
				points++;

			if (points <= most)
				continue;

			most = points;
			best = GetWord(sector);
		}

		return best;
	}

	//------------------------------------------------------------------------------------------------
	//! \param[in] sector see RIS_WcsDefence
	protected int GetWord(int sector)
	{
		if (sector % 2 == 0)
			return sector / 2;

		// Between two of them the side tells more
		if (sector < 4)
			return RIS_EVoiceWord.RIGHT;

		return RIS_EVoiceWord.LEFT;
	}

	//------------------------------------------------------------------------------------------------
	//! \return true when that word is not wrong for that direction
	protected bool IsNear(int word, int sector)
	{
		int apart = (sector - word * 2 + 8) % 8;
		return apart <= 1 || apart == 7;
	}

	//------------------------------------------------------------------------------------------------
	protected bool IsSaid(int sector)
	{
		foreach (int word : m_aSaid)
		{
			if (IsNear(word, sector))
				return true;
		}

		return false;
	}

	//------------------------------------------------------------------------------------------------
	//! When the helicopter turns, what was told before is not right any more
	protected void ForgetPassed()
	{
		if (m_Defence.m_aSectors.IsEmpty())
			return;

		for (int i = m_aSaid.Count() - 1; i >= 0; i--)
		{
			bool isRight;
			foreach (int sector : m_Defence.m_aSectors)
			{
				isRight = isRight || IsNear(m_aSaid[i], sector);
			}

			if (!isRight)
				m_aSaid.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	override protected void Reset()
	{
		super.Reset();
		m_fKind = -1;
		m_aSaid.Clear();
	}
}
